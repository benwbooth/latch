#include "ben_common.hpp"

int64_t core_json___add_node(ben::Array<JsonNode>& nodes, const ben::String& kind, const ben::String& str_v, int64_t int_v, bool bool_v) {
  BEN_TRACE_FN("core_json___add_node", "src/core_json.ben", 25);
  BEN_TRACE_LINE(26);
  auto id = __ben_field_or_len(nodes);
  BEN_TRACE_LINE(27);
  nodes.push_back(JsonNode{kind, str_v, int_v, bool_v, {}, {}, {}});
  BEN_TRACE_LINE(28);
  return id;
}

int64_t core_json___skip_ws(const ben::String& s, int64_t pos_in) {
  BEN_TRACE_FN("core_json___skip_ws", "src/core_json.ben", 30);
  BEN_TRACE_LINE(31);
  auto pos = pos_in;
  BEN_TRACE_LINE(32);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(33);
  while ((pos < n)) {
    auto c = ben::str_byte_at(s, pos);
    if (((((c == static_cast<int64_t>(32LL)) || (c == static_cast<int64_t>(9LL))) || (c == static_cast<int64_t>(10LL))) || (c == static_cast<int64_t>(13LL)))) {
      pos += static_cast<int64_t>(1LL);
    } else {
      break;
    }
  }
  BEN_TRACE_LINE(39);
  return pos;
}

ben::Array<ben::String> core_json___parse_str(const ben::String& s, int64_t pos_in) {
  BEN_TRACE_FN("core_json___parse_str", "src/core_json.ben", 41);
  BEN_TRACE_LINE(42);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(43);
  auto pos = (pos_in + static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(44);
  auto out = ben::String("");
  BEN_TRACE_LINE(45);
  while ((pos < n)) {
    auto c = ben::str_byte_at(s, pos);
    if ((c == static_cast<int64_t>(34LL))) {
      return ben::make_arr_or_tup(out, ben::to_str((pos + static_cast<int64_t>(1LL))));
    }
    if (((c == static_cast<int64_t>(92LL)) && ((pos + static_cast<int64_t>(1LL)) < n))) {
      pos += static_cast<int64_t>(1LL);
      auto e = ben::str_byte_at(s, pos);
      if ((e == static_cast<int64_t>(110LL))) {
        out += ben::String("\n");
      } else {
        if ((e == static_cast<int64_t>(114LL))) {
          out += ben::String("\r");
        } else {
          if ((e == static_cast<int64_t>(116LL))) {
            out += ben::String("\t");
          } else {
            out += ben::str_from_byte(e);
          }
        }
      }
      pos += static_cast<int64_t>(1LL);
    } else {
      out += ben::str_from_byte(c);
      pos += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(64);
  return ben::make_arr_or_tup(ben::move(out), ben::to_str(pos));
}

JsonParseRes core_json___parse_val(ben::Array<JsonNode>& nodes, const ben::String& s, int64_t pos_in) {
  BEN_TRACE_FN("core_json___parse_val", "src/core_json.ben", 66);
  BEN_TRACE_LINE(67);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(68);
  auto pos = core_json___skip_ws(s, pos_in);
  BEN_TRACE_LINE(69);
  if ((pos >= n)) {
    return JsonParseRes{core_json___add_node(nodes, ben::String("null"), ben::String(""), static_cast<int64_t>(0LL), false), pos};
  }
  BEN_TRACE_LINE(71);
  auto c = ben::str_byte_at(s, pos);
  BEN_TRACE_LINE(72);
  if ((c == static_cast<int64_t>(34LL))) {
    auto sr = core_json___parse_str(s, pos);
    auto id = core_json___add_node(nodes, ben::String("str"), ben::get_idx<0>(sr), static_cast<int64_t>(0LL), false);
    return JsonParseRes{ben::move(id), string__parse_i64(ben::get_idx<1>(sr), (pos + static_cast<int64_t>(1LL)))};
  }
  BEN_TRACE_LINE(76);
  if ((c == static_cast<int64_t>(123LL))) {
    auto id = core_json___add_node(nodes, ben::String("obj"), ben::String(""), static_cast<int64_t>(0LL), false);
    pos += static_cast<int64_t>(1LL);
    pos = core_json___skip_ws(s, pos);
    if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(125LL)))) {
      return JsonParseRes{id, (pos + static_cast<int64_t>(1LL))};
    }
    ben::Array<ben::String> keys;
    ben::Array<int64_t> vals;
    while ((pos < n)) {
      pos = core_json___skip_ws(s, pos);
      if (((pos >= n) || (ben::str_byte_at(s, pos) != static_cast<int64_t>(34LL)))) {
        break;
      }
      auto kr = core_json___parse_str(s, pos);
      pos = core_json___skip_ws(s, string__parse_i64(ben::get_idx<1>(kr), (pos + static_cast<int64_t>(1LL))));
      if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(58LL)))) {
        pos += static_cast<int64_t>(1LL);
      }
      auto vr = core_json___parse_val(nodes, s, pos);
      keys.push_back(ben::get_idx<0>(kr));
      vals.push_back(vr.id);
      pos = core_json___skip_ws(s, vr.pos);
      if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(44LL)))) {
        pos += static_cast<int64_t>(1LL);
      } else {
        if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(125LL)))) {
          pos += static_cast<int64_t>(1LL);
          break;
        } else {
          break;
        }
      }
    }
    auto nd = nodes[id];
    nd.keys = ben::move(keys);
    nd.vals = ben::move(vals);
    nodes.set(id, ben::move(nd));
    return JsonParseRes{ben::move(id), pos};
  }
  BEN_TRACE_LINE(108);
  if ((c == static_cast<int64_t>(91LL))) {
    auto id = core_json___add_node(nodes, ben::String("arr"), ben::String(""), static_cast<int64_t>(0LL), false);
    pos += static_cast<int64_t>(1LL);
    pos = core_json___skip_ws(s, pos);
    if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(93LL)))) {
      return JsonParseRes{id, (pos + static_cast<int64_t>(1LL))};
    }
    ben::Array<int64_t> items;
    while ((pos < n)) {
      auto vr = core_json___parse_val(nodes, s, pos);
      items.push_back(vr.id);
      pos = core_json___skip_ws(s, vr.pos);
      if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(44LL)))) {
        pos += static_cast<int64_t>(1LL);
      } else {
        if (((pos < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(93LL)))) {
          pos += static_cast<int64_t>(1LL);
          break;
        } else {
          break;
        }
      }
    }
    auto nd = nodes[id];
    nd.items = ben::move(items);
    nodes.set(id, ben::move(nd));
    return JsonParseRes{ben::move(id), pos};
  }
  BEN_TRACE_LINE(130);
  if (ben::str_starts_with(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("true"))) {
    return JsonParseRes{core_json___add_node(nodes, ben::String("bool"), ben::String("true"), static_cast<int64_t>(1LL), true), (pos + static_cast<int64_t>(4LL))};
  }
  BEN_TRACE_LINE(132);
  if (ben::str_starts_with(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("false"))) {
    return JsonParseRes{core_json___add_node(nodes, ben::String("bool"), ben::String("false"), static_cast<int64_t>(0LL), false), (pos + static_cast<int64_t>(5LL))};
  }
  BEN_TRACE_LINE(134);
  if (ben::str_starts_with(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("null"))) {
    return JsonParseRes{core_json___add_node(nodes, ben::String("null"), ben::String(""), static_cast<int64_t>(0LL), false), (pos + static_cast<int64_t>(4LL))};
  }
  BEN_TRACE_LINE(136);
  auto start = pos;
  BEN_TRACE_LINE(137);
  while ((pos < n)) {
    auto ch = ben::str_byte_at(s, pos);
    if ((((((((ch == static_cast<int64_t>(44LL)) || (ch == static_cast<int64_t>(125LL))) || (ch == static_cast<int64_t>(93LL))) || (ch == static_cast<int64_t>(32LL))) || (ch == static_cast<int64_t>(10LL))) || (ch == static_cast<int64_t>(13LL))) || (ch == static_cast<int64_t>(9LL)))) {
      break;
    }
    pos += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(142);
  auto raw_num = ben::ben_slice(s, start, pos);
  BEN_TRACE_LINE(143);
  int64_t iv = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(144);
  auto dot = string__index_of(raw_num, ben::String("."));
  BEN_TRACE_LINE(145);
  if ((dot >= static_cast<int64_t>(0LL))) {
    iv = string__parse_i64(ben::ben_slice(raw_num, static_cast<int64_t>(0LL), dot), static_cast<int64_t>(0LL));
  } else {
    iv = string__parse_i64(raw_num, static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(149);
  return JsonParseRes{core_json___add_node(nodes, ben::String("int"), raw_num, iv, false), ben::move(pos)};
}

JsonVal core_json__parse_json(const ben::String& s) {
  BEN_TRACE_FN("core_json__parse_json", "src/core_json.ben", 151);
  BEN_TRACE_LINE(152);
  ben::Array<JsonNode> nodes;
  BEN_TRACE_LINE(153);
  auto res = core_json___parse_val(nodes, s, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(154);
  return JsonVal{JsonDoc{ben::move(nodes)}, res.id};
}

ben::String core_json__j_kind(const JsonVal& v) {
  BEN_TRACE_FN("core_json__j_kind", "src/core_json.ben", 156);
  BEN_TRACE_LINE(157);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return ben::String("null");
  }
  BEN_TRACE_LINE(159);
  return v.doc.nodes[v.id].kind;
}

JsonVal core_json__j_get(const JsonVal& v, const ben::String& key) {
  BEN_TRACE_FN("core_json__j_get", "src/core_json.ben", 161);
  BEN_TRACE_LINE(162);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return JsonVal{v.doc, (-static_cast<int64_t>(1LL))};
  }
  BEN_TRACE_LINE(164);
  auto nd = v.doc.nodes[v.id];
  BEN_TRACE_LINE(165);
  if ((nd.kind != ben::String("obj"))) {
    return JsonVal{v.doc, (-static_cast<int64_t>(1LL))};
  }
  BEN_TRACE_LINE(167);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(168);
  while ((i < __ben_field_or_len(__ben_field_or_keys(nd)))) {
    if ((__ben_field_or_keys(nd)[i] == key)) {
      return JsonVal{v.doc, nd.vals[i]};
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(172);
  return JsonVal{v.doc, (-static_cast<int64_t>(1LL))};
}

ben::Array<JsonVal> core_json__j_items(const JsonVal& v) {
  BEN_TRACE_FN("core_json__j_items", "src/core_json.ben", 174);
  BEN_TRACE_LINE(175);
  ben::Array<JsonVal> out;
  BEN_TRACE_LINE(176);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return out;
  }
  BEN_TRACE_LINE(178);
  auto nd = v.doc.nodes[v.id];
  BEN_TRACE_LINE(179);
  { auto __ben_iter = nd.items;
  for (const auto& cid : __ben_iter) {
    out.push_back(JsonVal{v.doc, cid});
  } }
  BEN_TRACE_LINE(181);
  return out;
}

ben::Array<ben::String> core_json__j_keys(const JsonVal& v) {
  BEN_TRACE_FN("core_json__j_keys", "src/core_json.ben", 183);
  BEN_TRACE_LINE(184);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return {};
  }
  BEN_TRACE_LINE(186);
  return __ben_field_or_keys(v.doc.nodes[v.id]);
}

ben::String core_json__j_str_or(const JsonVal& v, const ben::String& fallback) {
  BEN_TRACE_FN("core_json__j_str_or", "src/core_json.ben", 188);
  BEN_TRACE_LINE(189);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return fallback;
  }
  BEN_TRACE_LINE(191);
  auto nd = v.doc.nodes[v.id];
  BEN_TRACE_LINE(192);
  if ((nd.kind == ben::String("str"))) {
    return nd.str_v;
  }
  BEN_TRACE_LINE(194);
  return fallback;
}

int64_t core_json__j_int_or(const JsonVal& v, int64_t fallback) {
  BEN_TRACE_FN("core_json__j_int_or", "src/core_json.ben", 196);
  BEN_TRACE_LINE(197);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return fallback;
  }
  BEN_TRACE_LINE(199);
  auto nd = v.doc.nodes[v.id];
  BEN_TRACE_LINE(200);
  if ((nd.kind == ben::String("int"))) {
    return nd.int_v;
  }
  BEN_TRACE_LINE(202);
  return fallback;
}

bool core_json__j_bool_or(const JsonVal& v, bool fallback) {
  BEN_TRACE_FN("core_json__j_bool_or", "src/core_json.ben", 204);
  BEN_TRACE_LINE(205);
  if (((v.id < static_cast<int64_t>(0LL)) || (v.id >= __ben_field_or_len(v.doc.nodes)))) {
    return fallback;
  }
  BEN_TRACE_LINE(207);
  auto nd = v.doc.nodes[v.id];
  BEN_TRACE_LINE(208);
  if ((nd.kind == ben::String("bool"))) {
    return nd.bool_v;
  }
  BEN_TRACE_LINE(210);
  return fallback;
}

ben::String core_json__q_str(const ben::String& s) {
  BEN_TRACE_FN("core_json__q_str", "src/core_json.ben", 212);
  BEN_TRACE_LINE(213);
  return json__quote(s);
}

