#include "tl_model.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

#include "tl_kernels.h"

namespace tl {
namespace {

template <class T>
T number(const uint8_t* p) {
  T v;
  memcpy(&v, p, sizeof v);
  return v;
}

// --- small float helpers, written so that compilers can use their wide registers ---

inline float fast_exp(float x) {
  x = x < -87.0f ? -87.0f : x > 87.0f ? 87.0f : x;
  const float t = x * 1.44269504f;
  const float whole = static_cast<float>(static_cast<int>(t + (t < 0 ? -0.5f : 0.5f)));
  const float f = x - whole * 0.693359375f + whole * 2.12194440e-4f;
  const float y = 1.0f + f * (1.0f + f * (0.5f + f * (1.6666667e-1f + f * (4.1666667e-2f + f * (8.3333333e-3f + f * 1.3888889e-3f)))));
  const int32_t e = (static_cast<int32_t>(whole) + 127) << 23;
  float p;
  memcpy(&p, &e, 4);
  return y * p;
}

void softmax(float* v, int n) {
  float top = v[0];
  for (int i = 1; i < n; ++i) top = std::max(top, v[i]);
  float sum = 0;
  for (int i = 0; i < n; ++i) v[i] = fast_exp(v[i] - top);
  for (int i = 0; i < n; ++i) sum += v[i];
  const float k = 1.0f / sum;
  for (int i = 0; i < n; ++i) v[i] *= k;
}

inline void add_scaled(float* to, const float* from, float k, int n) {
  for (int i = 0; i < n; ++i) to[i] += from[i] * k;
}

struct Matrix {               // each row holds the weights of one output
  const int8_t* w = nullptr;  // inside the file
  int in = 0, out = 0;
  float in_scale = 1, unscale = 1;
};
struct Affine {
  Matrix m;
  std::vector<float> bias;  // empty: none
};
struct Norm {
  std::vector<float> scale, bias;
};
struct Attention {
  Affine q, k, v, o;
  Norm norm;
};
struct Forward {
  Affine a, b;
  Norm norm;
};
struct EncoderLayer {
  Attention self;
  Forward forward;
};
struct DecoderLayer {
  Affine x, forget;
  Norm norm;
  Attention context;
  Forward forward;
};

void normalize(const Norm& n, float* v, int count, int size) {
  for (int r = 0; r < count; ++r, v += size) {
    float s[4] = {0, 0, 0, 0};
    for (int i = 0; i < size; i += 4)
      for (int k = 0; k < 4; ++k) s[k] += v[i + k];
    const float mean = (s[0] + s[1] + s[2] + s[3]) / static_cast<float>(size);
    float q[4] = {0, 0, 0, 0};
    for (int i = 0; i < size; i += 4)
      for (int k = 0; k < 4; ++k) q[k] += (v[i + k] - mean) * (v[i + k] - mean);
    const float d = 1.0f / std::sqrt((q[0] + q[1] + q[2] + q[3]) / static_cast<float>(size) + 1e-6f);
    const float *a = n.scale.data(), *b = n.bias.data();
    for (int i = 0; i < size; ++i) v[i] = a[i] * ((v[i] - mean) * d) + b[i];
  }
}

}  // namespace

struct Model::Data {
  ModelFiles files;
  Vocab source, target;
  bool shared = true;
  int dim = 0, heads = 8;
  Matrix source_words, target_words;  // embeddings; the target's are also the weights of the last layer
  float out_scale = 1;
  std::vector<float> out_bias;
  std::vector<EncoderLayer> encoder;
  std::vector<DecoderLayer> decoder;
  DotRows rows = nullptr;
  std::vector<float> wave;  // the speeds of the position signal

  // work space, kept between sentences
  std::vector<int8_t> q8;
  std::vector<int32_t> sums;

  // --- loading ---
  struct Item {
    uint64_t type = 0;
    int rows = 0, cols = 0;
    const uint8_t* data = nullptr;
    size_t size = 0;
  };
  std::map<std::string, Item> items;
  std::string wrong;

  bool fail(const std::string& s) {
    if (wrong.empty()) wrong = s;
    return false;
  }

  bool read_items(std::string& yaml) {
    const Bytes& f = files.model;
    const uint64_t size = f.size();
    if (size < 16 || number<uint64_t>(f.data()) != 1) return fail("this is not a translation model file");
    const uint64_t n = number<uint64_t>(f.data() + 8);
    if (n == 0 || n > 20000 || 16 + n * 32 > size) return fail("the model file is damaged");
    uint64_t at = 16 + n * 32;
    std::vector<std::string> names;
    std::vector<Item> list;
    const auto head = [&](uint64_t i, int k) { return number<uint64_t>(f.data() + 16 + i * 32 + static_cast<uint64_t>(k) * 8); };
    for (uint64_t i = 0; i < n; ++i) {
      const uint64_t len = head(i, 0);
      if (len == 0 || len > 1000 || at + len > size) return fail("the model file is damaged");
      names.emplace_back(reinterpret_cast<const char*>(f.data() + at), static_cast<size_t>(len - 1));
      at += len;
    }
    for (uint64_t i = 0; i < n; ++i) {
      const uint64_t dims = head(i, 2);
      if (dims == 0 || dims > 4 || at + dims * 4 > size) return fail("the model file is damaged");
      Item x;
      x.type = head(i, 1);
      int64_t r = 1, c = 1;
      for (uint64_t k = 0; k < dims; ++k) {
        const int32_t v = number<int32_t>(f.data() + at + k * 4);
        if (v <= 0 || v > (1 << 24)) return fail("the model file is damaged");
        if (k + 1 < dims) r *= v;
        else c = v;
        if (r > (1 << 24)) return fail("the model file is damaged");
      }
      x.rows = static_cast<int>(r);
      x.cols = static_cast<int>(c);
      at += dims * 4;
      list.push_back(x);
    }
    if (at + 8 > size) return fail("the model file is damaged");
    const uint64_t gap = number<uint64_t>(f.data() + at);
    at += 8;
    if (gap > size - at) return fail("the model file is damaged");
    at += gap;
    for (uint64_t i = 0; i < n; ++i) {
      const uint64_t len = head(i, 3);
      if (len > size - at) return fail("the model file is cut short");
      list[i].data = f.data() + at;
      list[i].size = static_cast<size_t>(len);
      at += len;
      if (names[i] == "special:model.yml") yaml.assign(reinterpret_cast<const char*>(list[i].data), list[i].size);
      items[names[i]] = list[i];
    }
    return true;
  }

  static std::string option(const std::string& yaml, const std::string& name) {
    size_t at = yaml.compare(0, name.size() + 1, name + ":") == 0 ? 0 : yaml.find("\n" + name + ":");
    if (at == std::string::npos) return "";
    if (at) ++at;
    at += name.size() + 1;
    size_t end = yaml.find('\n', at);
    if (end == std::string::npos) end = yaml.size();
    std::string v = yaml.substr(at, end - at);
    while (!v.empty() && (v[0] == ' ' || v[0] == '"')) v.erase(0, 1);
    while (!v.empty() && (v.back() == ' ' || v.back() == '"' || v.back() == '\r' || v.back() == 0)) v.pop_back();
    return v;
  }

  bool floats(const std::string& name, int count, std::vector<float>& to) {
    const auto it = items.find(name);
    if (it == items.end()) return fail("the model has no part \"" + name + "\"");
    const Item& x = it->second;
    if (x.type != 0x404 || static_cast<int64_t>(x.rows) * x.cols != count || x.size < static_cast<size_t>(count) * 4) return fail("the part \"" + name + "\" has the wrong size");
    to.resize(static_cast<size_t>(count));
    memcpy(to.data(), x.data, static_cast<size_t>(count) * 4);
    for (float v : to)
      if (!std::isfinite(v)) return fail("the part \"" + name + "\" is damaged");
    return true;
  }

  // The file keeps each matrix with one output per row. The factor that made its numbers small follows them.
  bool matrix(const std::string& name, int in, int out, const std::string& alpha, Matrix& m, bool words = false) {
    const auto it = items.find(name);
    if (it == items.end()) return fail("the model has no part \"" + name + "\"");
    const Item& x = it->second;
    const int64_t count = static_cast<int64_t>(in) * out;
    const bool size_ok = words ? x.rows == out && x.cols == in : x.rows == in && x.cols == out;
    if (x.type != 0x4101 || !size_ok || x.size < static_cast<size_t>(count) + 4)
      return fail(x.type == 0x4101 ? "the part \"" + name + "\" has the wrong size" : "the model's numbers have an unknown form (only 8-bit \"intgemm\" models work)");
    m.w = reinterpret_cast<const int8_t*>(x.data);
    m.in = in;
    m.out = out;
    // -128 can't be used by the fast calculations. Marian doesn't write it.
    int8_t* w = const_cast<int8_t*>(m.w);
    for (int64_t i = 0; i < count; ++i)
      if (w[i] == -128) w[i] = -127;
    const float b = number<float>(x.data + count);
    std::vector<float> a;
    if (!alpha.empty()) {
      if (!floats(alpha, 1, a)) return false;
      if (!(a[0] > 0)) return fail("the part \"" + alpha + "\" is damaged");
      m.in_scale = a[0];
    }
    if (!std::isfinite(b) || !(b > 0)) return fail("the part \"" + name + "\" is damaged");
    m.unscale = 1.0f / (m.in_scale * b);
    if (!std::isfinite(m.unscale)) return fail("the part \"" + name + "\" is damaged");
    return true;
  }
  bool affine(const std::string& w, const std::string& b, int in, int out, Affine& a) {
    return matrix(w, in, out, w + "_QuantMultA", a.m) && (b.empty() || floats(b, out, a.bias));
  }
  bool norm(const std::string& p, Norm& n) { return floats(p + "_ln_scale", dim, n.scale) && floats(p + "_ln_bias", dim, n.bias); }
  bool attention(const std::string& p, Attention& a) {
    return affine(p + "_Wq", p + "_bq", dim, dim, a.q) && affine(p + "_Wk", p + "_bk", dim, dim, a.k) && affine(p + "_Wv", p + "_bv", dim, dim, a.v) &&
           affine(p + "_Wo", p + "_bo", dim, dim, a.o) && norm(p + "_Wo", a.norm);
  }
  bool forward_part(const std::string& p, int wide, Forward& f) {
    return affine(p + "_W1", p + "_b1", dim, wide, f.a) && affine(p + "_W2", p + "_b2", wide, dim, f.b) && norm(p + "_ffn", f.norm);
  }

  // How to squeeze the input of the last layer. Some models have it as a number, others only as one 8-bit number with its factor
  bool last_scale(const char* packed) {
    std::vector<float> a;
    if (items.count("none_QuantMultA")) {
      if (!floats("none_QuantMultA", 1, a)) return false;
      out_scale = a[0];
    } else {
      const auto it = items.find(packed);
      if (it == items.end() || it->second.type != 0x4101 || it->second.size < 5) return fail(std::string("the model has no part \"") + packed + "\"");
      out_scale = static_cast<float>(static_cast<int8_t>(it->second.data[0])) / number<float>(it->second.data + 1);
    }
    return (std::isfinite(out_scale) && out_scale > 0) || fail("the scale of the last layer is damaged");
  }

  bool read_model() {
    std::string yaml;
    if (!read_items(yaml)) return false;
    if (yaml.empty()) return fail("the model doesn't say how it is built");
    const auto want = [&](const char* name, const char* value) {
      const std::string v = option(yaml, name);
      return v == value || fail(std::string("this kind of model is not supported (") + name + ": " + v + ")");
    };
    const auto whole = [&](const char* name, int lo, int hi, int& to) {
      const std::string v = option(yaml, name);
      if (v.empty() || v.size() > 6 || v.find_first_not_of("0123456789") != std::string::npos) return fail(std::string("the model doesn't say its ") + name);
      to = std::stoi(v);
      return (to >= lo && to <= hi) || fail(std::string("this kind of model is not supported (") + name + ": " + v + ")");
    };
    int enc = 0, dec = 0, wide = 0;
    if (!want("type", "transformer") || !want("transformer-decoder-autoreg", "rnn") || !want("dec-cell", "ssru") || !want("transformer-ffn-activation", "relu") ||
        !want("transformer-postprocess", "dan") || !want("transformer-preprocess", "") || !want("transformer-ffn-depth", "2") || !want("transformer-train-position-embeddings", "false") ||
        !whole("dim-emb", 16, 4096, dim) || !whole("transformer-heads", 1, 64, heads) || !whole("enc-depth", 1, 48, enc) || !whole("dec-depth", 1, 48, dec) ||
        !whole("transformer-dim-ffn", 16, 16384, wide))
      return false;
    const std::string wide2 = option(yaml, "transformer-decoder-dim-ffn");
    if (!wide2.empty() && wide2 != "0" && wide2 != std::to_string(wide)) return fail("this kind of model is not supported (transformer-decoder-dim-ffn)");
    if (dim % heads || dim % 8 || wide % 8) return fail("this kind of model is not supported (dim-emb: " + std::to_string(dim) + ")");
    const int sv = static_cast<int>(source.size()), tv = static_cast<int>(target.size());
    const bool one = items.count("Wemb") > 0;
    if (one && !shared && sv != tv) return fail("the model and the vocabulary don't belong together");
    if (!matrix(one ? "Wemb" : "encoder_Wemb", dim, sv, "", source_words, true) || !matrix(one ? "Wemb" : "decoder_Wemb", dim, tv, "", target_words, true) ||
        !floats("decoder_ff_logit_out_b", tv, out_bias))
      return false;
    if (!last_scale(one ? "Wemb_QuantMultA" : "decoder_Wemb_QuantMultA")) return false;
    encoder.resize(static_cast<size_t>(enc));
    decoder.resize(static_cast<size_t>(dec));
    for (int i = 0; i < enc; ++i) {
      const std::string p = "encoder_l" + std::to_string(i + 1);
      if (!attention(p + "_self", encoder[static_cast<size_t>(i)].self) || !forward_part(p + "_ffn", wide, encoder[static_cast<size_t>(i)].forward)) return false;
    }
    for (int i = 0; i < dec; ++i) {
      const std::string p = "decoder_l" + std::to_string(i + 1);
      DecoderLayer& l = decoder[static_cast<size_t>(i)];
      if (!affine(p + "_rnn_W", "", dim, dim, l.x) || !affine(p + "_rnn_Wf", p + "_rnn_bf", dim, dim, l.forget) || !norm(p + "_rnn_ffn", l.norm) ||
          !attention(p + "_context", l.context) || !forward_part(p + "_ffn", wide, l.forward))
        return false;
    }
    wave.resize(static_cast<size_t>(dim / 2));
    const float step = std::log(10000.0f) / (static_cast<float>(dim) / 2 - 1);
    for (size_t i = 0; i < wave.size(); ++i) wave[i] = std::exp(-step * static_cast<float>(i));
    items.clear();
    return true;
  }

  // --- running ---

  void squeeze(const float* x, int n, float scale) {
    q8.resize(static_cast<size_t>(n));
    int8_t* q = q8.data();
    for (int i = 0; i < n; ++i) {
      float v = x[i] * scale;
      v = v < -127.0f ? -127.0f : v > 127.0f ? 127.0f : v;
      q[i] = static_cast<int8_t>(static_cast<int>(v + (v < 0 ? -0.5f : 0.5f)));
    }
  }
  void run(const Affine& a, const float* x, int count, std::vector<float>& to) {
    const size_t out = static_cast<size_t>(a.m.out);
    to.resize(static_cast<size_t>(count) * out);
    sums.resize(out);
    for (int t = 0; t < count; ++t) {
      squeeze(x + static_cast<size_t>(t) * a.m.in, a.m.in, a.m.in_scale);
      rows(q8.data(), a.m.w, nullptr, a.m.out, a.m.in, sums.data());
      float* y = to.data() + static_cast<size_t>(t) * out;
      const float k = a.m.unscale;
      if (a.bias.empty())
        for (size_t i = 0; i < out; ++i) y[i] = static_cast<float>(sums[i]) * k;
      else
        for (size_t i = 0; i < out; ++i) y[i] = static_cast<float>(sums[i]) * k + a.bias[i];
    }
  }

  // Keys lie by number first, so that one step of the sum handles all words at once
  static void turn(const std::vector<float>& k, int words, int size, std::vector<float>& to) {
    to.resize(k.size());
    for (int s = 0; s < words; ++s)
      for (int i = 0; i < size; ++i) to[static_cast<size_t>(i) * words + s] = k[static_cast<size_t>(s) * size + i];
  }
  void attend(const std::vector<float>& q, int count, const std::vector<float>& kt, const std::vector<float>& v, int words, std::vector<float>& to, float* first_head) {
    const int part = dim / heads;
    const float scale = 1.0f / std::sqrt(static_cast<float>(part));
    to.assign(static_cast<size_t>(count) * dim, 0.0f);
    std::vector<float> w(static_cast<size_t>(words));
    for (int t = 0; t < count; ++t)
      for (int h = 0; h < heads; ++h) {
        std::fill(w.begin(), w.end(), 0.0f);
        for (int i = 0; i < part; ++i) add_scaled(w.data(), kt.data() + static_cast<size_t>(h * part + i) * words, q[static_cast<size_t>(t) * dim + h * part + i] * scale, words);
        softmax(w.data(), words);
        if (h == 0 && first_head) memcpy(first_head, w.data(), w.size() * 4);
        float* y = to.data() + static_cast<size_t>(t) * dim + h * part;
        for (int s = 0; s < words; ++s) add_scaled(y, v.data() + static_cast<size_t>(s) * dim + h * part, w[static_cast<size_t>(s)], part);
      }
  }
  void forward(const Forward& f, std::vector<float>& x, int count, std::vector<float>& t1, std::vector<float>& t2) {
    run(f.a, x.data(), count, t1);
    for (float& v : t1) v = v > 0 ? v : 0;
    run(f.b, t1.data(), count, t2);
    for (size_t i = 0; i < x.size(); ++i) x[i] += t2[i];
    normalize(f.norm, x.data(), count, dim);
  }
  void look_up(const Matrix& words, uint32_t id, float* to) const {
    const int8_t* w = words.w + static_cast<size_t>(id) * dim;
    const float k = words.unscale * std::sqrt(static_cast<float>(dim));
    for (int i = 0; i < dim; ++i) to[i] = static_cast<float>(w[i]) * k;
  }
  void add_place(int place, float* to) const {
    const size_t half = wave.size();
    for (size_t i = 0; i < half; ++i) {
      const float v = static_cast<float>(place) * wave[i];
      to[i] += std::sin(v);
      to[half + i] += std::cos(v);
    }
  }

};

Model::Model() : d_(new Data) {}
Model::~Model() = default;
const Vocab& Model::source() const { return d_->source; }
const Vocab& Model::target() const { return d_->shared ? d_->source : d_->target; }

size_t Model::memory() const {
  const ModelFiles& f = d_->files;
  return f.model.capacity() + f.source_vocab.capacity() + f.target_vocab.capacity() +
         (d_->source.size() + d_->target.size()) * 28;
}

bool Model::load(ModelFiles&& files, std::string& error) {
  d_.reset(new Data);
  Data& d = *d_;
  d.files = std::move(files);
  d.rows = dot_rows();
  d.shared = d.files.target_vocab.empty() || d.files.target_vocab == d.files.source_vocab;
  if (d.shared) Bytes().swap(d.files.target_vocab);
  const Bytes& tv = d.shared ? d.files.source_vocab : d.files.target_vocab;
  if (!d.source.load(d.files.source_vocab.data(), d.files.source_vocab.size(), error) || !d.target.load(tv.data(), tv.size(), error)) return false;
  if (!d.read_model()) {
    error = d.wrong;
    d_.reset(new Data);
    return false;
  }
  return true;
}

bool Model::translate(const std::vector<Token>& in, std::vector<uint32_t>& out, std::vector<uint32_t>& from, const std::function<bool()>& stop) {
  Data& d = *d_;
  const int dim = d.dim, words = static_cast<int>(in.size()) + 1;
  const size_t D = static_cast<size_t>(dim);
  out.clear();
  from.clear();

  std::vector<float> x(static_cast<size_t>(words) * D), q, k, kt, v, y, o, t1, t2;
  for (int i = 0; i < words; ++i) {
    d.look_up(d.source_words, i + 1 < words ? in[static_cast<size_t>(i)].id : d.source.eos(), x.data() + static_cast<size_t>(i) * D);
    d.add_place(i, x.data() + static_cast<size_t>(i) * D);
  }
  for (const EncoderLayer& l : d.encoder) {
    if (stop && stop()) return false;
    d.run(l.self.q, x.data(), words, q);
    d.run(l.self.k, x.data(), words, k);
    d.run(l.self.v, x.data(), words, v);
    Data::turn(k, words, dim, kt);
    d.attend(q, words, kt, v, words, y, nullptr);
    d.run(l.self.o, y.data(), words, o);
    for (size_t i = 0; i < x.size(); ++i) x[i] += o[i];
    normalize(l.self.norm, x.data(), words, dim);
    d.forward(l.forward, x, words, t1, t2);
  }

  // All words are possible. Marian can be given a list of likely words for each source word (Mozilla's lex files): twice as fast, but
  // for single sentences the translations are worse, see "The word list" in docs/HANDOFF.md
  std::vector<int32_t> score(d.out_bias.size());
  const float out_unscale = 1.0f / d.out_scale * d.target_words.unscale;  // the words' own in_scale is 1

  struct Kept {
    std::vector<float> kt, v, cell;
  };
  std::vector<Kept> kept(d.decoder.size());
  for (size_t i = 0; i < kept.size(); ++i) {
    d.run(d.decoder[i].context.k, x.data(), words, k);
    Data::turn(k, words, dim, kept[i].kt);
    d.run(d.decoder[i].context.v, x.data(), words, kept[i].v);
    kept[i].cell.assign(D, 0.0f);
  }
  const uint32_t eos = target().eos(), unk = target().unk();
  const int most = words * 2 + 8;
  std::vector<float> z(D), f, look(static_cast<size_t>(words));
  for (int step = 0; step < most; ++step) {
    if (stop && stop()) return false;
    if (step) d.look_up(d.target_words, out.back(), z.data());
    else std::fill(z.begin(), z.end(), 0.0f);
    d.add_place(step, z.data());
    for (size_t i = 0; i < d.decoder.size(); ++i) {
      const DecoderLayer& l = d.decoder[i];
      Kept& s = kept[i];
      d.run(l.x, z.data(), 1, y);
      d.run(l.forget, z.data(), 1, f);
      for (size_t j = 0; j < D; ++j) {
        const float g = 1.0f / (1.0f + fast_exp(-f[j]));
        const float c = g * s.cell[j] + (1.0f - g) * y[j];
        s.cell[j] = c;
        z[j] += c > 0 ? c : 0;
      }
      normalize(l.norm, z.data(), 1, dim);
      d.run(l.context.q, z.data(), 1, q);
      d.attend(q, 1, s.kt, s.v, words, y, i + 1 == d.decoder.size() ? look.data() : nullptr);
      d.run(l.context.o, y.data(), 1, o);
      for (size_t j = 0; j < D; ++j) z[j] += o[j];
      normalize(l.context.norm, z.data(), 1, dim);
      d.forward(l.forward, z, 1, t1, t2);
    }
    d.squeeze(z.data(), dim, d.out_scale);
    d.rows(d.q8.data(), d.target_words.w, nullptr, static_cast<int>(score.size()), dim, score.data());
    uint32_t best = 0;
    float top = -1e30f;
    for (uint32_t i = 0; i < score.size(); ++i) {
      const float s = static_cast<float>(score[i]) * out_unscale + d.out_bias[i];
      if (s > top && i != unk) top = s, best = i;
    }
    if (best == eos) break;
    out.push_back(best);
    from.push_back(static_cast<uint32_t>(std::max_element(look.begin(), look.end()) - look.begin()));
  }
  return true;
}

}  // namespace tl
