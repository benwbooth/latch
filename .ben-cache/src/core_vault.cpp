#include "ben_common.hpp"

int64_t core_vault___kdbx_epoch_offset() {
  BEN_TRACE_FN("core_vault___kdbx_epoch_offset", "src/core_vault.ben", 98);
  BEN_TRACE_LINE(99);
  return static_cast<int64_t>(62135596800LL);
}

ben::Array<int64_t> core_vault___chacha20_cipher_uuid() {
  BEN_TRACE_FN("core_vault___chacha20_cipher_uuid", "src/core_vault.ben", 101);
  BEN_TRACE_LINE(102);
  return ben::make_arr_or_tup(static_cast<int64_t>(0xd6LL), static_cast<int64_t>(0x03LL), static_cast<int64_t>(0x8aLL), static_cast<int64_t>(0x2bLL), static_cast<int64_t>(0x8bLL), static_cast<int64_t>(0x6fLL), static_cast<int64_t>(0x4cLL), static_cast<int64_t>(0xb5LL), static_cast<int64_t>(0xa5LL), static_cast<int64_t>(0x24LL), static_cast<int64_t>(0x33LL), static_cast<int64_t>(0x9aLL), static_cast<int64_t>(0x31LL), static_cast<int64_t>(0xdbLL), static_cast<int64_t>(0xb5LL), static_cast<int64_t>(0x9aLL));
}

ben::Array<int64_t> core_vault___aes_cipher_uuid() {
  BEN_TRACE_FN("core_vault___aes_cipher_uuid", "src/core_vault.ben", 104);
  BEN_TRACE_LINE(105);
  return ben::make_arr_or_tup(static_cast<int64_t>(0x31LL), static_cast<int64_t>(0xc1LL), static_cast<int64_t>(0xf2LL), static_cast<int64_t>(0xe6LL), static_cast<int64_t>(0xbfLL), static_cast<int64_t>(0x71LL), static_cast<int64_t>(0x43LL), static_cast<int64_t>(0x50LL), static_cast<int64_t>(0xbeLL), static_cast<int64_t>(0x58LL), static_cast<int64_t>(0x05LL), static_cast<int64_t>(0x21LL), static_cast<int64_t>(0x6aLL), static_cast<int64_t>(0xfcLL), static_cast<int64_t>(0x5aLL), static_cast<int64_t>(0xffLL));
}

ben::Array<int64_t> core_vault___argon2d_kdf_uuid() {
  BEN_TRACE_FN("core_vault___argon2d_kdf_uuid", "src/core_vault.ben", 107);
  BEN_TRACE_LINE(108);
  return ben::make_arr_or_tup(static_cast<int64_t>(0xefLL), static_cast<int64_t>(0x63LL), static_cast<int64_t>(0x6dLL), static_cast<int64_t>(0xdfLL), static_cast<int64_t>(0x8cLL), static_cast<int64_t>(0x29LL), static_cast<int64_t>(0x44LL), static_cast<int64_t>(0x4bLL), static_cast<int64_t>(0x91LL), static_cast<int64_t>(0xf7LL), static_cast<int64_t>(0xa9LL), static_cast<int64_t>(0xa4LL), static_cast<int64_t>(0x03LL), static_cast<int64_t>(0xe3LL), static_cast<int64_t>(0x0aLL), static_cast<int64_t>(0x0cLL));
}

ben::Array<int64_t> core_vault___argon2id_kdf_uuid() {
  BEN_TRACE_FN("core_vault___argon2id_kdf_uuid", "src/core_vault.ben", 110);
  BEN_TRACE_LINE(111);
  return ben::make_arr_or_tup(static_cast<int64_t>(0x9eLL), static_cast<int64_t>(0x29LL), static_cast<int64_t>(0x8bLL), static_cast<int64_t>(0x19LL), static_cast<int64_t>(0x56LL), static_cast<int64_t>(0xdbLL), static_cast<int64_t>(0x47LL), static_cast<int64_t>(0x73LL), static_cast<int64_t>(0xb2LL), static_cast<int64_t>(0x3dLL), static_cast<int64_t>(0xfcLL), static_cast<int64_t>(0x3eLL), static_cast<int64_t>(0xc6LL), static_cast<int64_t>(0xf0LL), static_cast<int64_t>(0xa1LL), static_cast<int64_t>(0xe6LL));
}

ben::Array<int64_t> core_vault___aes_kdf_uuid() {
  BEN_TRACE_FN("core_vault___aes_kdf_uuid", "src/core_vault.ben", 113);
  BEN_TRACE_LINE(114);
  return ben::make_arr_or_tup(static_cast<int64_t>(0xc9LL), static_cast<int64_t>(0xd9LL), static_cast<int64_t>(0xf3LL), static_cast<int64_t>(0x9aLL), static_cast<int64_t>(0x62LL), static_cast<int64_t>(0x8aLL), static_cast<int64_t>(0x44LL), static_cast<int64_t>(0x60LL), static_cast<int64_t>(0xbfLL), static_cast<int64_t>(0x74LL), static_cast<int64_t>(0x0dLL), static_cast<int64_t>(0x08LL), static_cast<int64_t>(0xc1LL), static_cast<int64_t>(0x8aLL), static_cast<int64_t>(0x4fLL), static_cast<int64_t>(0xeaLL));
}

bool core_vault___bytes_eq(const ben::Array<int64_t>& a, const ben::Array<int64_t>& b) {
  BEN_TRACE_FN("core_vault___bytes_eq", "src/core_vault.ben", 116);
  BEN_TRACE_LINE(117);
  if ((__ben_field_or_len(a) != __ben_field_or_len(b))) {
    return false;
  }
  BEN_TRACE_LINE(119);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(120);
  while ((i < __ben_field_or_len(a))) {
    if (((a[i] & static_cast<int64_t>(255LL)) != (b[i] & static_cast<int64_t>(255LL)))) {
      return false;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(124);
  return true;
}

ben::String core_vault___two_digits(int64_t n) {
  BEN_TRACE_FN("core_vault___two_digits", "src/core_vault.ben", 126);
  BEN_TRACE_LINE(127);
  if ((n < static_cast<int64_t>(10LL))) {
    return (ben::String("0") + ben::to_str(n));
  }
  BEN_TRACE_LINE(129);
  return ben::to_str(n);
}

ben::String core_vault__format_utc_time(int64_t secs) {
  BEN_TRACE_FN("core_vault__format_utc_time", "src/core_vault.ben", 131);
  BEN_TRACE_LINE(132);
  if ((secs <= static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(134);
  auto days = (secs / static_cast<int64_t>(86400LL));
  BEN_TRACE_LINE(135);
  auto rem = (secs % static_cast<int64_t>(86400LL));
  BEN_TRACE_LINE(136);
  auto hh = (rem / static_cast<int64_t>(3600LL));
  BEN_TRACE_LINE(137);
  auto mm = ((rem % static_cast<int64_t>(3600LL)) / static_cast<int64_t>(60LL));
  BEN_TRACE_LINE(138);
  auto z = (days + static_cast<int64_t>(719468LL));
  BEN_TRACE_LINE(139);
  auto era = (z / static_cast<int64_t>(146097LL));
  BEN_TRACE_LINE(140);
  auto doe = (z - (era * static_cast<int64_t>(146097LL)));
  BEN_TRACE_LINE(141);
  auto yoe = ((((doe - (doe / static_cast<int64_t>(1460LL))) + (doe / static_cast<int64_t>(36524LL))) - (doe / static_cast<int64_t>(146096LL))) / static_cast<int64_t>(365LL));
  BEN_TRACE_LINE(142);
  auto y = (yoe + (era * static_cast<int64_t>(400LL)));
  BEN_TRACE_LINE(143);
  auto doy = (doe - (((static_cast<int64_t>(365LL) * yoe) + (yoe / static_cast<int64_t>(4LL))) - (yoe / static_cast<int64_t>(100LL))));
  BEN_TRACE_LINE(144);
  auto mp = (((static_cast<int64_t>(5LL) * doy) + static_cast<int64_t>(2LL)) / static_cast<int64_t>(153LL));
  BEN_TRACE_LINE(145);
  auto d = ((doy - (((static_cast<int64_t>(153LL) * mp) + static_cast<int64_t>(2LL)) / static_cast<int64_t>(5LL))) + static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(146);
  auto m = (mp + static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(147);
  if ((mp >= static_cast<int64_t>(10LL))) {
    m = (mp - static_cast<int64_t>(9LL));
  }
  BEN_TRACE_LINE(149);
  if ((m <= static_cast<int64_t>(2LL))) {
    y += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(151);
  return (ben::to_str(y) + ben::String("-") + ben::to_str(core_vault___two_digits(m)) + ben::String("-") + ben::to_str(core_vault___two_digits(d)) + ben::String(" ") + ben::to_str(core_vault___two_digits(hh)) + ben::String(":") + ben::to_str(core_vault___two_digits(mm)) + ben::String(" UTC"));
}

ben::String core_vault___fmt_iso(int64_t secs) {
  BEN_TRACE_FN("core_vault___fmt_iso", "src/core_vault.ben", 153);
  BEN_TRACE_LINE(154);
  return core_vault__format_utc_time(secs);
}

ben::String core_vault___xml_escape(const ben::String& s) {
  BEN_TRACE_FN("core_vault___xml_escape", "src/core_vault.ben", 156);
  BEN_TRACE_LINE(157);
  auto out = ben::String("");
  BEN_TRACE_LINE(158);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(159);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(160);
  while ((i < n)) {
    auto c = ben::str_byte_at(s, i);
    if ((c == static_cast<int64_t>(38LL))) {
      out += ben::String("&amp;");
    } else {
      if ((c == static_cast<int64_t>(60LL))) {
        out += ben::String("&lt;");
      } else {
        if ((c == static_cast<int64_t>(62LL))) {
          out += ben::String("&gt;");
        } else {
          if ((c == static_cast<int64_t>(34LL))) {
            out += ben::String("&quot;");
          } else {
            if ((c == static_cast<int64_t>(39LL))) {
              out += ben::String("&apos;");
            } else {
              out += ben::str_from_byte(c);
            }
          }
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(175);
  return out;
}

ben::String core_vault___xml_unescape(const ben::String& s) {
  BEN_TRACE_FN("core_vault___xml_unescape", "src/core_vault.ben", 177);
  BEN_TRACE_LINE(178);
  if ((!ben::contains_any(s, ben::String("&")))) {
    return s;
  }
  BEN_TRACE_LINE(180);
  return string__replace(string__replace(string__replace(string__replace(string__replace(s, ben::make_arr_or_tup(ben::String("&lt;"), ben::String("<"))), ben::make_arr_or_tup(ben::String("&gt;"), ben::String(">"))), ben::make_arr_or_tup(ben::String("&quot;"), ben::String("\""))), ben::make_arr_or_tup(ben::String("&apos;"), ben::String("'"))), ben::make_arr_or_tup(ben::String("&amp;"), ben::String("&")));
}

ben::String core_vault___encode_kdbx4_time(int64_t unix_secs) {
  BEN_TRACE_FN("core_vault___encode_kdbx4_time", "src/core_vault.ben", 182);
  BEN_TRACE_LINE(183);
  auto kdbx_secs = (unix_secs + core_vault___kdbx_epoch_offset());
  BEN_TRACE_LINE(184);
  ben::Array<int64_t> b;
  BEN_TRACE_LINE(185);
  core_crypto__push_u64_le(b, kdbx_secs);
  BEN_TRACE_LINE(186);
  return core_crypto__base64_encode_bytes(b);
}

int64_t core_vault___decode_kdbx_time(const ben::String& raw) {
  BEN_TRACE_FN("core_vault___decode_kdbx_time", "src/core_vault.ben", 188);
  BEN_TRACE_LINE(189);
  auto t = raw.trim();
  BEN_TRACE_LINE(190);
  if (t.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(192);
  if ((ben::contains_any(t, ben::String("-")) && ben::contains_any(t, ben::String(":")))) {
    return ben::time_unix_secs();
  }
  BEN_TRACE_LINE(194);
  auto b = core_crypto__base64_decode_bytes(t);
  BEN_TRACE_LINE(195);
  if ((__ben_field_or_len(b) >= static_cast<int64_t>(8LL))) {
    auto ks = core_crypto__read_u64_le(b, static_cast<int64_t>(0LL));
    auto us = (ks - core_vault___kdbx_epoch_offset());
    if ((us > static_cast<int64_t>(0LL))) {
      return us;
    }
  }
  BEN_TRACE_LINE(200);
  return static_cast<int64_t>(0LL);
}

ben::String core_vault___uuid_to_b64(const ben::String& u) {
  BEN_TRACE_FN("core_vault___uuid_to_b64", "src/core_vault.ben", 202);
  BEN_TRACE_LINE(203);
  return core_crypto__base64_encode_bytes(core_crypto__str_to_uuid_bytes(u));
}

ben::String core_vault___b64_to_uuid(const ben::String& s) {
  BEN_TRACE_FN("core_vault___b64_to_uuid", "src/core_vault.ben", 205);
  BEN_TRACE_LINE(206);
  auto b = core_crypto__base64_decode_bytes(s.trim());
  BEN_TRACE_LINE(207);
  if ((__ben_field_or_len(b) >= static_cast<int64_t>(16LL))) {
    return core_crypto__uuid_bytes_to_str(b);
  }
  BEN_TRACE_LINE(209);
  return core_crypto__new_uuid();
}

ben::Array<int64_t> core_vault___keyfile_hash(const ben::Array<int64_t>& kf_bytes) {
  BEN_TRACE_FN("core_vault___keyfile_hash", "src/core_vault.ben", 212);
  BEN_TRACE_LINE(213);
  if ((__ben_field_or_len(kf_bytes) == static_cast<int64_t>(32LL))) {
    return kf_bytes;
  }
  BEN_TRACE_LINE(215);
  if ((__ben_field_or_len(kf_bytes) == static_cast<int64_t>(64LL))) {
    auto s = core_crypto__str_from_bytes(kf_bytes);
    auto hx = core_crypto__bytes_from_hex(s);
    if ((__ben_field_or_len(hx) == static_cast<int64_t>(32LL))) {
      return hx;
    }
  }
  BEN_TRACE_LINE(220);
  auto txt = core_crypto__str_from_bytes(kf_bytes);
  BEN_TRACE_LINE(221);
  if ((ben::contains_any(txt, ben::String("<KeyFile")) && ben::contains_any(txt, ben::String("<Data")))) {
    auto ds = string__index_of(txt, ben::String("<Data"));
    auto gt = string__index_of(ben::ben_slice(txt, ds, static_cast<int64_t>(txt.size())), ben::String(">"));
    auto end_d = string__index_of(ben::ben_slice(txt, ds, static_cast<int64_t>(txt.size())), ben::String("</Data>"));
    if (((gt >= static_cast<int64_t>(0LL)) && (end_d > gt))) {
      auto inner = ben::ben_slice(txt, ((ds + gt) + static_cast<int64_t>(1LL)), (ds + end_d)).trim();
      auto dec = core_crypto__base64_decode_bytes(inner);
      if ((__ben_field_or_len(dec) == static_cast<int64_t>(32LL))) {
        return dec;
      }
      if ((!dec.empty())) {
        return core_crypto__sha256_bytes(dec);
      }
    }
  }
  BEN_TRACE_LINE(232);
  return core_crypto__sha256_bytes(kf_bytes);
}

ben::Array<int64_t> core_vault___composite_key(const ben::String& password, const ben::Array<int64_t>& kf_bytes, bool has_pw) {
  BEN_TRACE_FN("core_vault___composite_key", "src/core_vault.ben", 234);
  BEN_TRACE_LINE(235);
  ben::Array<int64_t> combined;
  BEN_TRACE_LINE(236);
  if (has_pw) {
    auto pw_hash = core_crypto__sha256_bytes(core_crypto__bytes_from_str(password));
    core_crypto__append_bytes(combined, pw_hash);
  }
  BEN_TRACE_LINE(239);
  if ((!kf_bytes.empty())) {
    auto kf_hash = core_vault___keyfile_hash(kf_bytes);
    core_crypto__append_bytes(combined, kf_hash);
  }
  BEN_TRACE_LINE(242);
  return core_crypto__sha256_bytes(combined);
}

int64_t core_vault___xml_skip_prolog(const ben::String& s, int64_t pos_in) {
  BEN_TRACE_FN("core_vault___xml_skip_prolog", "src/core_vault.ben", 258);
  BEN_TRACE_LINE(259);
  auto pos = pos_in;
  BEN_TRACE_LINE(260);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(261);
  while ((pos < n)) {
    auto c = ben::str_byte_at(s, pos);
    if (((((c == static_cast<int64_t>(32LL)) || (c == static_cast<int64_t>(9LL))) || (c == static_cast<int64_t>(10LL))) || (c == static_cast<int64_t>(13LL)))) {
      pos += static_cast<int64_t>(1LL);
    } else {
      if (((((pos + static_cast<int64_t>(1LL)) < n) && (ben::str_byte_at(s, pos) == static_cast<int64_t>(60LL))) && (ben::str_byte_at(s, (pos + static_cast<int64_t>(1LL))) == static_cast<int64_t>(63LL)))) {
        auto end_q = string__index_of(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("?>"));
        if ((end_q < static_cast<int64_t>(0LL))) {
          break;
        }
        pos = ((pos + end_q) + static_cast<int64_t>(2LL));
      } else {
        if ((((pos + static_cast<int64_t>(3LL)) < n) && (ben::ben_slice(s, pos, (pos + static_cast<int64_t>(4LL))) == ben::String("<!--")))) {
          auto end_c = string__index_of(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("-->"));
          if ((end_c < static_cast<int64_t>(0LL))) {
            break;
          }
          pos = ((pos + end_c) + static_cast<int64_t>(3LL));
        } else {
          break;
        }
      }
    }
  }
  BEN_TRACE_LINE(277);
  return pos;
}

XmlParseRes core_vault___xml_parse_elem(ben::Array<XmlNode>& nodes, const ben::String& s, int64_t pos_in) {
  BEN_TRACE_FN("core_vault___xml_parse_elem", "src/core_vault.ben", 279);
  BEN_TRACE_LINE(280);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(281);
  auto pos = core_vault___xml_skip_prolog(s, pos_in);
  BEN_TRACE_LINE(282);
  if (((pos >= n) || (ben::str_byte_at(s, pos) != static_cast<int64_t>(60LL)))) {
    auto id = __ben_field_or_len(nodes);
    nodes.push_back(XmlNode{ben::String(""), ben::String(""), ben::String(""), {}});
    return XmlParseRes{ben::move(id), pos};
  }
  BEN_TRACE_LINE(286);
  pos += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(287);
  auto tag_start = pos;
  BEN_TRACE_LINE(288);
  while ((pos < n)) {
    auto c = ben::str_byte_at(s, pos);
    if (((((((c == static_cast<int64_t>(32LL)) || (c == static_cast<int64_t>(9LL))) || (c == static_cast<int64_t>(10LL))) || (c == static_cast<int64_t>(13LL))) || (c == static_cast<int64_t>(62LL))) || (c == static_cast<int64_t>(47LL)))) {
      break;
    }
    pos += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(293);
  auto tag = ben::ben_slice(s, tag_start, pos);
  BEN_TRACE_LINE(294);
  auto attr_start = pos;
  BEN_TRACE_LINE(295);
  while (((pos < n) && (ben::str_byte_at(s, pos) != static_cast<int64_t>(62LL)))) {
    pos += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(297);
  if ((pos >= n)) {
    auto id = __ben_field_or_len(nodes);
    nodes.push_back(XmlNode{ben::move(tag), ben::String(""), ben::String(""), {}});
    return XmlParseRes{ben::move(id), pos};
  }
  BEN_TRACE_LINE(301);
  auto self_close = false;
  BEN_TRACE_LINE(302);
  auto attr_end = pos;
  BEN_TRACE_LINE(303);
  if (((pos > attr_start) && (ben::str_byte_at(s, (pos - static_cast<int64_t>(1LL))) == static_cast<int64_t>(47LL)))) {
    self_close = true;
    attr_end = (pos - static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(306);
  auto attrs = ben::ben_slice(s, attr_start, attr_end).trim();
  BEN_TRACE_LINE(307);
  pos += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(308);
  auto id = __ben_field_or_len(nodes);
  BEN_TRACE_LINE(309);
  nodes.push_back(XmlNode{ben::move(tag), ben::move(attrs), ben::String(""), {}});
  BEN_TRACE_LINE(310);
  if (self_close) {
    return XmlParseRes{id, pos};
  }
  BEN_TRACE_LINE(313);
  ben::Array<int64_t> children;
  BEN_TRACE_LINE(314);
  auto text_acc = ben::String("");
  BEN_TRACE_LINE(315);
  while ((pos < n)) {
    if ((ben::str_byte_at(s, pos) == static_cast<int64_t>(60LL))) {
      if ((((pos + static_cast<int64_t>(1LL)) < n) && (ben::str_byte_at(s, (pos + static_cast<int64_t>(1LL))) == static_cast<int64_t>(47LL)))) {
        auto gt = string__index_of(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String(">"));
        if ((gt >= static_cast<int64_t>(0LL))) {
          pos = ((pos + gt) + static_cast<int64_t>(1LL));
        } else {
          pos = n;
        }
        break;
      } else {
        if ((((pos + static_cast<int64_t>(3LL)) < n) && (ben::ben_slice(s, pos, (pos + static_cast<int64_t>(4LL))) == ben::String("<!--")))) {
          auto ec = string__index_of(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("-->"));
          if ((ec >= static_cast<int64_t>(0LL))) {
            pos = ((pos + ec) + static_cast<int64_t>(3LL));
          } else {
            pos = n;
          }
          continue;
        } else {
          auto cr = core_vault___xml_parse_elem(nodes, s, pos);
          if ((!nodes[cr.id].tag.empty())) {
            children.push_back(cr.id);
          }
          if ((cr.pos <= pos)) {
            pos += static_cast<int64_t>(1LL);
          } else {
            pos = cr.pos;
          }
        }
      }
    } else {
      auto lt = string__index_of(ben::ben_slice(s, pos, static_cast<int64_t>(s.size())), ben::String("<"));
      if ((lt < static_cast<int64_t>(0LL))) {
        text_acc += ben::ben_slice(s, pos, static_cast<int64_t>(s.size()));
        pos = n;
      } else {
        text_acc += ben::ben_slice(s, pos, (pos + lt));
        pos = (pos + lt);
      }
    }
  }
  BEN_TRACE_LINE(347);
  auto nd = nodes[id];
  BEN_TRACE_LINE(348);
  nd.text = core_vault___xml_unescape(text_acc);
  BEN_TRACE_LINE(349);
  nd.children = ben::move(children);
  BEN_TRACE_LINE(350);
  nodes.set(id, ben::move(nd));
  BEN_TRACE_LINE(351);
  return XmlParseRes{ben::move(id), ben::move(pos)};
}

int64_t core_vault___xml_child(const XmlDoc& doc, int64_t nid, const ben::String& name) {
  BEN_TRACE_FN("core_vault___xml_child", "src/core_vault.ben", 353);
  BEN_TRACE_LINE(354);
  if (((nid < static_cast<int64_t>(0LL)) || (nid >= __ben_field_or_len(doc.nodes)))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(356);
  { auto __ben_iter = doc.nodes[nid].children;
  for (const auto& cid : __ben_iter) {
    if ((doc.nodes[cid].tag == name)) {
      return cid;
    }
  } }
  BEN_TRACE_LINE(359);
  BEN_TRACE_LINE(359);
  return (-static_cast<int64_t>(1LL));
}

ben::String core_vault___xml_child_text(const XmlDoc& doc, int64_t nid, const ben::String& name) {
  BEN_TRACE_FN("core_vault___xml_child_text", "src/core_vault.ben", 361);
  BEN_TRACE_LINE(362);
  auto cid = core_vault___xml_child(doc, nid, name);
  BEN_TRACE_LINE(363);
  if ((cid < static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(365);
  return doc.nodes[cid].text;
}

ben::String core_vault___decrypt_field_val(StreamCipher& sc, const XmlDoc& doc, int64_t val_id) {
  BEN_TRACE_FN("core_vault___decrypt_field_val", "src/core_vault.ben", 367);
  BEN_TRACE_LINE(368);
  auto val_node = doc.nodes[val_id];
  BEN_TRACE_LINE(369);
  if ((ben::contains_any(val_node.attrs, ben::String("Protected=\"True\"")) || ben::contains_any(val_node.attrs, ben::String("Protected='True'")))) {
    auto raw = core_crypto__base64_decode_bytes(val_node.text.trim());
    if (raw.empty()) {
      return ben::String("");
    }
    auto plain = core_crypto__stream_cipher_xor(sc, raw);
    return core_crypto__str_from_bytes(plain);
  }
  BEN_TRACE_LINE(375);
  return val_node.text;
}

Entry core_vault___parse_entry_xml(StreamCipher& sc, const XmlDoc& doc, int64_t eid, const ben::String& grp_uuid, const ben::String& grp_name, bool in_rb, bool parse_hist) {
  BEN_TRACE_FN("core_vault___parse_entry_xml", "src/core_vault.ben", 377);
  BEN_TRACE_LINE(378);
  auto en = doc.nodes[eid];
  BEN_TRACE_LINE(379);
  auto e = Entry{core_crypto__new_uuid(), grp_uuid, grp_name, ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), {}, static_cast<int64_t>(0LL), false, ben::String(""), true, ben::String(""), ben::String(""), false, {}, ben::time_unix_secs(), ben::time_unix_secs(), ben::time_unix_secs(), false, static_cast<int64_t>(0LL), in_rb, ben::String(""), {}};
  BEN_TRACE_LINE(407);
  auto raw_u = core_vault___xml_child_text(doc, eid, ben::String("UUID"));
  BEN_TRACE_LINE(408);
  if ((!raw_u.empty())) {
    e.uuid = core_vault___b64_to_uuid(raw_u);
  }
  BEN_TRACE_LINE(410);
  auto icon_s = core_vault___xml_child_text(doc, eid, ben::String("IconID"));
  BEN_TRACE_LINE(411);
  if ((!icon_s.empty())) {
    e.icon_id = string__parse_i64(icon_s, static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(413);
  auto tags_s = core_vault___xml_child_text(doc, eid, ben::String("Tags"));
  BEN_TRACE_LINE(414);
  if ((!tags_s.empty())) {
    { auto __ben_iter = ben::str_split(string__replace(tags_s, ben::make_arr_or_tup(ben::String(";"), ben::String(","))), ben::String(","));
    for (const auto& tk : __ben_iter) {
      auto tt = tk.trim();
      if ((!tt.empty())) {
        e.tags.push_back(tt);
        if ((tt.to_lower() == ben::String("favorite"))) {
          e.favorite = true;
        }
      }
    } }
  }
  BEN_TRACE_LINE(422);
  auto tm_id = core_vault___xml_child(doc, eid, ben::String("Times"));
  BEN_TRACE_LINE(423);
  if ((tm_id >= static_cast<int64_t>(0LL))) {
    auto cs = core_vault___decode_kdbx_time(core_vault___xml_child_text(doc, tm_id, ben::String("CreationTime")));
    auto ms = core_vault___decode_kdbx_time(core_vault___xml_child_text(doc, tm_id, ben::String("LastModificationTime")));
    auto ls = core_vault___decode_kdbx_time(core_vault___xml_child_text(doc, tm_id, ben::String("LocationChanged")));
    if ((cs > static_cast<int64_t>(0LL))) {
      e.created_secs = ben::move(cs);
    }
    if ((ms > static_cast<int64_t>(0LL))) {
      e.modified_secs = ben::move(ms);
    }
    if ((ls > static_cast<int64_t>(0LL))) {
      e.location_changed_secs = ben::move(ls);
    }
    auto ex_s = core_vault___xml_child_text(doc, tm_id, ben::String("Expires")).trim().to_lower();
    e.expires = (ex_s == ben::String("true"));
    e.expiry_secs = core_vault___decode_kdbx_time(core_vault___xml_child_text(doc, tm_id, ben::String("ExpiryTime")));
  }
  BEN_TRACE_LINE(437);
  auto totp_seed = ben::String("");
  BEN_TRACE_LINE(438);
  auto totp_settings = ben::String("");
  BEN_TRACE_LINE(439);
  { auto __ben_iter = en.children;
  for (const auto& cid : __ben_iter) {
    auto cn = doc.nodes[cid];
    if ((cn.tag == ben::String("String"))) {
      auto k = core_vault___xml_child_text(doc, cid, ben::String("Key"));
      auto v = ben::String("");
      auto is_prot = false;
      auto vid = core_vault___xml_child(doc, cid, ben::String("Value"));
      if ((vid >= static_cast<int64_t>(0LL))) {
        auto vn = doc.nodes[vid];
        is_prot = (ben::contains_any(vn.attrs, ben::String("Protected=\"True\"")) || ben::contains_any(vn.attrs, ben::String("Protected='True'")));
        v = core_vault___decrypt_field_val(sc, doc, vid);
      }
      if ((k == ben::String("Title"))) {
        e.title = v;
      } else {
        if ((k == ben::String("UserName"))) {
          e.username = v;
        } else {
          if ((k == ben::String("Password"))) {
            e.password = v;
          } else {
            if ((k == ben::String("URL"))) {
              e.url = v;
            } else {
              if ((k == ben::String("Notes"))) {
                e.notes = v;
              } else {
                if ((k == ben::String("otp"))) {
                  e.totp_uri = v;
                } else {
                  if ((k == ben::String("TOTP Seed"))) {
                    totp_seed = v;
                  } else {
                    if ((k == ben::String("TOTP Settings"))) {
                      totp_settings = v;
                    } else {
                      if ((!k.empty())) {
                        e.custom_fields.push_back(CustomField{k, v, is_prot});
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    } else {
      if ((cn.tag == ben::String("AutoType"))) {
        auto en_s = core_vault___xml_child_text(doc, cid, ben::String("Enabled")).trim().to_lower();
        e.autotype_enabled = (en_s != ben::String("false"));
        e.autotype_sequence = core_vault___xml_child_text(doc, cid, ben::String("DefaultSequence"));
        auto aid = core_vault___xml_child(doc, cid, ben::String("Association"));
        if ((aid >= static_cast<int64_t>(0LL))) {
          e.autotype_window = core_vault___xml_child_text(doc, aid, ben::String("Window"));
        }
      } else {
        if ((cn.tag == ben::String("CustomData"))) {
          { auto __ben_iter = cn.children;
          for (const auto& item_id : __ben_iter) {
            auto itn = doc.nodes[item_id];
            if (((itn.tag == ben::String("Cart")) || (itn.tag == ben::String("Item")))) {
              auto ck = core_vault___xml_child_text(doc, item_id, ben::String("Key"));
              auto cv = core_vault___xml_child_text(doc, item_id, ben::String("Value"));
              if ((ck == ben::String("Latch-Auto-Submit"))) {
                e.auto_submit = (cv.trim().to_lower() == ben::String("true"));
              } else {
                if ((ck == ben::String("Latch-Previous-Parent-Group"))) {
                  e.prev_parent_uuid = cv.trim();
                }
              }
            }
          } }
        }
      }
    }
  } }
  BEN_TRACE_LINE(486);
  if ((e.totp_uri.empty() && (!totp_seed.empty()))) {
    e.totp_uri = (ben::String("otpauth://totp/") + ben::to_str(e.title) + ben::String("?secret=") + ben::to_str(totp_seed));
    if ((!totp_settings.empty())) {
      auto parts = ben::str_split(totp_settings, ben::String(";"));
      if ((__ben_field_or_len(parts) >= static_cast<int64_t>(1LL))) {
        e.totp_uri = (ben::to_str(e.totp_uri) + ben::String("&period=") + ben::to_str(ben::get_idx<0>(parts)));
      }
      if ((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL))) {
        if ((ben::get_idx<1>(parts).to_upper() == ben::String("S"))) {
          e.totp_uri = (ben::to_str(e.totp_uri) + ben::String("&encoder=steam"));
        } else {
          e.totp_uri = (ben::to_str(e.totp_uri) + ben::String("&digits=") + ben::to_str(ben::get_idx<1>(parts)));
        }
      }
    }
  }
  BEN_TRACE_LINE(498);
  if (parse_hist) {
    auto hid = core_vault___xml_child(doc, eid, ben::String("History"));
    if ((hid >= static_cast<int64_t>(0LL))) {
      { auto __ben_iter = doc.nodes[hid].children;
      for (const auto& he_id : __ben_iter) {
        if ((doc.nodes[he_id].tag == ben::String("Entry"))) {
          auto sub = core_vault___parse_entry_xml(sc, doc, he_id, grp_uuid, grp_name, in_rb, false);
          e.history.push_back(HistoryItem{core_vault___fmt_iso(sub.modified_secs), sub.modified_secs, sub.title, sub.username, sub.password, sub.url, sub.notes, sub.totp_uri, sub.tags, sub.custom_fields});
        }
      } }
    }
  }
  BEN_TRACE_LINE(516);
  return e;
}

void core_vault___walk_group_xml(Vault& v, StreamCipher& sc, const XmlDoc& doc, int64_t gid, const ben::String& parent_uuid, bool in_rb_parent) {
  BEN_TRACE_FN("core_vault___walk_group_xml", "src/core_vault.ben", 518);
  BEN_TRACE_LINE(519);
  auto gn = doc.nodes[gid];
  BEN_TRACE_LINE(520);
  auto g_uuid = core_crypto__new_uuid();
  BEN_TRACE_LINE(521);
  auto raw_u = core_vault___xml_child_text(doc, gid, ben::String("UUID"));
  BEN_TRACE_LINE(522);
  if ((!raw_u.empty())) {
    g_uuid = core_vault___b64_to_uuid(raw_u);
  }
  BEN_TRACE_LINE(524);
  auto g_name = core_vault___xml_child_text(doc, gid, ben::String("Name"));
  BEN_TRACE_LINE(525);
  int64_t g_icon = static_cast<int64_t>(48LL);
  BEN_TRACE_LINE(526);
  auto icon_s = core_vault___xml_child_text(doc, gid, ben::String("IconID"));
  BEN_TRACE_LINE(527);
  if ((!icon_s.empty())) {
    g_icon = string__parse_i64(icon_s, static_cast<int64_t>(48LL));
  }
  BEN_TRACE_LINE(529);
  auto is_rb = in_rb_parent;
  BEN_TRACE_LINE(530);
  if ((((!v.recyclebin_uuid.empty()) && (g_uuid == v.recyclebin_uuid)) || (g_name == ben::String("Recycle Bin")))) {
    is_rb = true;
    if (v.recyclebin_uuid.empty()) {
      v.recyclebin_uuid = g_uuid;
    }
  }
  BEN_TRACE_LINE(535);
  if (parent_uuid.empty()) {
    v.root_uuid = g_uuid;
    if (((v.name.empty() && (!g_name.empty())) && (g_name != ben::String("Root")))) {
      v.name = g_name;
    }
  } else {
    v.groups.push_back(Group{g_uuid, parent_uuid, g_name, g_icon, is_rb, ben::time_unix_secs()});
  }
  BEN_TRACE_LINE(549);
  { auto __ben_iter = gn.children;
  for (const auto& cid : __ben_iter) {
    auto ctag = doc.nodes[cid].tag;
    if ((ctag == ben::String("Entry"))) {
      auto e = core_vault___parse_entry_xml(sc, doc, cid, g_uuid, g_name, is_rb, true);
      v.entries.push_back(e);
    } else {
      if ((ctag == ben::String("Group"))) {
        core_vault___walk_group_xml(v, sc, doc, cid, g_uuid, is_rb);
      }
    }
  } }
  BEN_TRACE_LINE(556);
  ben::Unit{};
}

void core_vault___parse_inner_xml(Vault& v, const ben::String& xml_str, bool is_chacha_stream, const ben::Array<int64_t>& stream_key) {
  BEN_TRACE_FN("core_vault___parse_inner_xml", "src/core_vault.ben", 558);
  BEN_TRACE_LINE(559);
  auto sc = core_crypto__stream_cipher_new(is_chacha_stream, stream_key);
  BEN_TRACE_LINE(560);
  ben::Array<XmlNode> nodes;
  BEN_TRACE_LINE(561);
  auto root_res = core_vault___xml_parse_elem(nodes, xml_str, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(562);
  auto doc = XmlDoc{ben::move(nodes)};
  BEN_TRACE_LINE(563);
  auto doc_id = root_res.id;
  BEN_TRACE_LINE(565);
  auto meta_id = core_vault___xml_child(doc, doc_id, ben::String("Meta"));
  BEN_TRACE_LINE(566);
  if ((meta_id >= static_cast<int64_t>(0LL))) {
    auto dn = core_vault___xml_child_text(doc, meta_id, ben::String("DatabaseName"));
    if ((!dn.empty())) {
      v.name = ben::move(dn);
    }
    auto dd = core_vault___xml_child_text(doc, meta_id, ben::String("DatabaseDescription"));
    if ((!dd.empty())) {
      v.description = ben::move(dd);
    }
    auto rbe = core_vault___xml_child_text(doc, meta_id, ben::String("RecycleBinEnabled")).trim().to_lower();
    v.recyclebin_enabled = (rbe != ben::String("false"));
    auto rbu = core_vault___xml_child_text(doc, meta_id, ben::String("RecycleBinUUID"));
    if ((!rbu.empty())) {
      v.recyclebin_uuid = core_vault___b64_to_uuid(rbu);
    }
    auto cd_id = core_vault___xml_child(doc, meta_id, ben::String("CustomData"));
    if ((cd_id >= static_cast<int64_t>(0LL))) {
      { auto __ben_iter = doc.nodes[cd_id].children;
      for (const auto& item_id : __ben_iter) {
        if ((doc.nodes[item_id].tag == ben::String("Item"))) {
          auto k = core_vault___xml_child_text(doc, item_id, ben::String("Key"));
          auto val_s = core_vault___xml_child_text(doc, item_id, ben::String("Value"));
          if (((k == ben::String("Latch-Browser-Associations")) && (!val_s.empty()))) {
            auto jv = core_json__parse_json(val_s);
            if ((core_json__j_kind(jv) == ben::String("arr"))) {
              { auto __ben_iter = core_json__j_items(jv);
              for (const auto& a : __ben_iter) {
                auto aid = core_json__j_str_or(core_json__j_get(a, ben::String("id")), ben::String(""));
                auto akey = core_json__j_str_or(core_json__j_get(a, ben::String("key")), ben::String(""));
                auto acat = core_json__j_str_or(core_json__j_get(a, ben::String("created_at")), ben::String(""));
                if ((!aid.empty())) {
                  v.associations.push_back(BrowserAssociation{aid, akey, acat});
                }
              } }
            }
          }
        }
      } }
    }
  }
  BEN_TRACE_LINE(594);
  auto rt_id = core_vault___xml_child(doc, doc_id, ben::String("Root"));
  BEN_TRACE_LINE(595);
  if ((rt_id >= static_cast<int64_t>(0LL))) {
    auto rg_id = core_vault___xml_child(doc, rt_id, ben::String("Group"));
    if ((rg_id >= static_cast<int64_t>(0LL))) {
      core_vault___walk_group_xml(v, sc, doc, rg_id, ben::String(""), false);
    }
    auto dos_id = core_vault___xml_child(doc, rt_id, ben::String("DeletedObjects"));
    if ((dos_id >= static_cast<int64_t>(0LL))) {
      { auto __ben_iter = doc.nodes[dos_id].children;
      for (const auto& did : __ben_iter) {
        if ((doc.nodes[did].tag == ben::String("DeletedObject"))) {
          auto du = core_vault___xml_child_text(doc, did, ben::String("UUID"));
          if ((!du.empty())) {
            auto dt = core_vault___decode_kdbx_time(core_vault___xml_child_text(doc, did, ben::String("DeletionTime")));
            v.deleted_objects.push_back(DeletedObject{core_vault___b64_to_uuid(du), dt});
          }
        }
      } }
    }
  }
  BEN_TRACE_LINE(607);
  ben::Unit{};
}

ben::Array<ben::Array<int64_t>> core_vault___parse_variant_dict(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_vault___parse_variant_dict", "src/core_vault.ben", 609);
  BEN_TRACE_LINE(611);
  int64_t kdf_type = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(612);
  int64_t iters = static_cast<int64_t>(3LL);
  BEN_TRACE_LINE(613);
  int64_t mem_kib = static_cast<int64_t>(65536LL);
  BEN_TRACE_LINE(614);
  int64_t lanes = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(615);
  ben::Array<int64_t> salt;
  BEN_TRACE_LINE(616);
  int64_t pos = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(617);
  while ((pos < __ben_field_or_len(data))) {
    auto vt = (data[pos] & static_cast<int64_t>(255LL));
    pos += static_cast<int64_t>(1LL);
    if ((vt == static_cast<int64_t>(0LL))) {
      break;
    }
    if (((pos + static_cast<int64_t>(4LL)) > __ben_field_or_len(data))) {
      break;
    }
    auto klen = core_crypto__read_u32_le(data, pos);
    pos += static_cast<int64_t>(4LL);
    if ((((pos + klen) + static_cast<int64_t>(4LL)) > __ben_field_or_len(data))) {
      break;
    }
    auto kname = core_crypto__str_from_bytes(core_crypto__slice_bytes(data, pos, (pos + klen)));
    pos += klen;
    auto vlen = core_crypto__read_u32_le(data, pos);
    pos += static_cast<int64_t>(4LL);
    if (((pos + vlen) > __ben_field_or_len(data))) {
      break;
    }
    auto val = core_crypto__slice_bytes(data, pos, (pos + vlen));
    pos += vlen;
    if (((kname == ben::String("$UUID")) && (__ben_field_or_len(val) == static_cast<int64_t>(16LL)))) {
      if (core_vault___bytes_eq(val, core_vault___aes_kdf_uuid())) {
        kdf_type = static_cast<int64_t>(0LL);
      } else {
        if (core_vault___bytes_eq(val, core_vault___argon2d_kdf_uuid())) {
          kdf_type = static_cast<int64_t>(1LL);
        } else {
          if (core_vault___bytes_eq(val, core_vault___argon2id_kdf_uuid())) {
            kdf_type = static_cast<int64_t>(2LL);
          }
        }
      }
    } else {
      if ((kname == ben::String("S"))) {
        salt = val;
      } else {
        if (((kname == ben::String("I")) || (kname == ben::String("R")))) {
          if ((__ben_field_or_len(val) >= static_cast<int64_t>(8LL))) {
            iters = core_crypto__read_u64_le(val, static_cast<int64_t>(0LL));
          } else {
            if ((__ben_field_or_len(val) >= static_cast<int64_t>(4LL))) {
              iters = core_crypto__read_u32_le(val, static_cast<int64_t>(0LL));
            }
          }
        } else {
          if (((kname == ben::String("M")) && (__ben_field_or_len(val) >= static_cast<int64_t>(8LL)))) {
            auto mem_bytes = core_crypto__read_u64_le(val, static_cast<int64_t>(0LL));
            mem_kib = (mem_bytes / static_cast<int64_t>(1024LL));
          } else {
            if (((kname == ben::String("P")) && (__ben_field_or_len(val) >= static_cast<int64_t>(4LL)))) {
              lanes = core_crypto__read_u32_le(val, static_cast<int64_t>(0LL));
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(655);
  return ben::make_arr_or_tup(ben::make_arr_or_tup(kdf_type, iters, mem_kib, lanes), ben::move(salt));
}

ben::Result<Vault, AppError> core_vault__vault_open(const ben::String& path, const ben::String& password, const ben::String& keyfile_path) {
  BEN_TRACE_FN("core_vault__vault_open", "src/core_vault.ben", 658);
  BEN_TRACE_LINE(659);
  ben::Array<int64_t> empty_b;
  BEN_TRACE_LINE(660);
  auto data = ben::or_else(core_security__read_file_bytes(path), empty_b);
  BEN_TRACE_LINE(661);
  if ((__ben_field_or_len(data) < static_cast<int64_t>(16LL))) {
    return __ben_try_err((ben::String("Couldn't read vault file: ") + ben::to_str(path)));
  }
  BEN_TRACE_LINE(663);
  auto sig1 = core_crypto__read_u32_le(data, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(664);
  auto sig2 = core_crypto__read_u32_le(data, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(665);
  if (((sig1 != static_cast<int64_t>(0x9aa2d903LL)) || (sig2 != static_cast<int64_t>(0xb54bfb67LL)))) {
    return __ben_try_err(ben::String("Not a valid KeePass (.kdbx) file."));
  }
  BEN_TRACE_LINE(667);
  auto ver_major = core_crypto__read_u16_le(data, static_cast<int64_t>(10LL));
  BEN_TRACE_LINE(668);
  if (((ver_major != static_cast<int64_t>(3LL)) && (ver_major != static_cast<int64_t>(4LL)))) {
    return __ben_try_err((ben::String("Unsupported KDBX version ") + ben::to_str(ver_major) + ben::String(".")));
  }
  BEN_TRACE_LINE(671);
  ben::Array<int64_t> kf_bytes;
  BEN_TRACE_LINE(672);
  if ((!keyfile_path.trim().empty())) {
    kf_bytes = ben::or_else(core_security__read_file_bytes(keyfile_path.trim()), empty_b);
    if (kf_bytes.empty()) {
      return __ben_try_err((ben::String("Couldn't read keyfile: ") + ben::to_str(keyfile_path)));
    }
  }
  BEN_TRACE_LINE(677);
  auto has_pw = (!password.empty());
  BEN_TRACE_LINE(678);
  if (((!has_pw) && kf_bytes.empty())) {
    return __ben_try_err(ben::String("Provide a master password, a key file, or both."));
  }
  BEN_TRACE_LINE(681);
  int64_t pos = static_cast<int64_t>(12LL);
  BEN_TRACE_LINE(682);
  auto is_chacha = false;
  BEN_TRACE_LINE(683);
  auto comp_gzip = true;
  BEN_TRACE_LINE(684);
  ben::Array<int64_t> master_seed;
  BEN_TRACE_LINE(685);
  ben::Array<int64_t> enc_iv;
  BEN_TRACE_LINE(686);
  int64_t kdf_type = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(687);
  int64_t iters = static_cast<int64_t>(3LL);
  BEN_TRACE_LINE(688);
  int64_t mem_kib = static_cast<int64_t>(65536LL);
  BEN_TRACE_LINE(689);
  int64_t lanes = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(690);
  ben::Array<int64_t> kdf_salt;
  BEN_TRACE_LINE(691);
  int64_t kdf_rounds_v3 = static_cast<int64_t>(6000LL);
  BEN_TRACE_LINE(692);
  ben::Array<int64_t> transform_seed_v3;
  BEN_TRACE_LINE(693);
  ben::Array<int64_t> stream_key_v3;
  BEN_TRACE_LINE(694);
  int64_t stream_id_v3 = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(695);
  ben::Array<int64_t> stream_start_v3;
  BEN_TRACE_LINE(697);
  while ((pos < __ben_field_or_len(data))) {
    auto fid = (data[pos] & static_cast<int64_t>(255LL));
    pos += static_cast<int64_t>(1LL);
    int64_t flen = static_cast<int64_t>(0LL);
    if ((ver_major == static_cast<int64_t>(4LL))) {
      if (((pos + static_cast<int64_t>(4LL)) > __ben_field_or_len(data))) {
        break;
      }
      flen = core_crypto__read_u32_le(data, pos);
      pos += static_cast<int64_t>(4LL);
    } else {
      if (((pos + static_cast<int64_t>(2LL)) > __ben_field_or_len(data))) {
        break;
      }
      flen = core_crypto__read_u16_le(data, pos);
      pos += static_cast<int64_t>(2LL);
    }
    if (((pos + flen) > __ben_field_or_len(data))) {
      return __ben_try_err(ben::String("Corrupt KDBX header."));
    }
    auto fval = core_crypto__slice_bytes(data, pos, (pos + flen));
    pos += flen;
    if ((fid == static_cast<int64_t>(0LL))) {
      break;
    } else {
      if ((fid == static_cast<int64_t>(2LL))) {
        if (core_vault___bytes_eq(fval, core_vault___chacha20_cipher_uuid())) {
          is_chacha = true;
        }
      } else {
        if (((fid == static_cast<int64_t>(3LL)) && (flen >= static_cast<int64_t>(4LL)))) {
          comp_gzip = (core_crypto__read_u32_le(fval, static_cast<int64_t>(0LL)) == static_cast<int64_t>(1LL));
        } else {
          if ((fid == static_cast<int64_t>(4LL))) {
            master_seed = fval;
          } else {
            if ((fid == static_cast<int64_t>(5LL))) {
              transform_seed_v3 = fval;
            } else {
              if (((fid == static_cast<int64_t>(6LL)) && (flen >= static_cast<int64_t>(8LL)))) {
                kdf_rounds_v3 = core_crypto__read_u64_le(fval, static_cast<int64_t>(0LL));
              } else {
                if ((fid == static_cast<int64_t>(7LL))) {
                  enc_iv = fval;
                } else {
                  if ((fid == static_cast<int64_t>(8LL))) {
                    stream_key_v3 = fval;
                  } else {
                    if ((fid == static_cast<int64_t>(9LL))) {
                      stream_start_v3 = fval;
                    } else {
                      if (((fid == static_cast<int64_t>(10LL)) && (flen >= static_cast<int64_t>(4LL)))) {
                        stream_id_v3 = core_crypto__read_u32_le(fval, static_cast<int64_t>(0LL));
                      } else {
                        if ((fid == static_cast<int64_t>(11LL))) {
                          auto vd = core_vault___parse_variant_dict(fval);
                          auto meta_arr = ben::get_idx<0>(vd);
                          kdf_type = ben::get_idx<0>(meta_arr);
                          iters = ben::get_idx<1>(meta_arr);
                          mem_kib = ben::get_idx<2>(meta_arr);
                          lanes = ben::get_idx<3>(meta_arr);
                          kdf_salt = ben::get_idx<1>(vd);
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(746);
  auto header_end = pos;
  BEN_TRACE_LINE(747);
  auto comp_key = core_vault___composite_key(password, kf_bytes, has_pw);
  BEN_TRACE_LINE(749);
  ben::Array<int64_t> plain_payload;
  BEN_TRACE_LINE(750);
  auto inner_chacha = false;
  BEN_TRACE_LINE(751);
  ben::Array<int64_t> inner_stream_key;
  BEN_TRACE_LINE(753);
  if ((ver_major == static_cast<int64_t>(4LL))) {
    if (((pos + static_cast<int64_t>(64LL)) > __ben_field_or_len(data))) {
      return __ben_try_err(ben::String("Truncated KDBX 4 header MAC."));
    }
    auto header_bytes = core_crypto__slice_bytes(data, static_cast<int64_t>(0LL), header_end);
    auto hdr_sha = core_crypto__slice_bytes(data, header_end, (header_end + static_cast<int64_t>(32LL)));
    auto hdr_hmac = core_crypto__slice_bytes(data, (header_end + static_cast<int64_t>(32LL)), (header_end + static_cast<int64_t>(64LL)));
    pos = (header_end + static_cast<int64_t>(64LL));
    auto calc_sha = core_crypto__sha256_bytes(header_bytes);
    if ((!core_vault___bytes_eq(calc_sha, hdr_sha))) {
      return __ben_try_err(ben::String("KDBX header SHA-256 mismatch."));
    }
    ben::Array<int64_t> transformed;
    if ((kdf_type == static_cast<int64_t>(0LL))) {
      transformed = core_crypto__aes_kdf_rounds(comp_key, kdf_salt, iters);
    } else {
      if ((kdf_type == static_cast<int64_t>(1LL))) {
        transformed = core_crypto__argon2_derive(ben::String("ARGON2D"), comp_key, kdf_salt, iters, mem_kib, lanes, static_cast<int64_t>(32LL));
      } else {
        transformed = core_crypto__argon2_derive(ben::String("ARGON2ID"), comp_key, kdf_salt, iters, mem_kib, lanes, static_cast<int64_t>(32LL));
      }
    }
    if ((__ben_field_or_len(transformed) != static_cast<int64_t>(32LL))) {
      return __ben_try_err(ben::String("Key derivation failed."));
    }
    ben::Array<int64_t> mk_in;
    core_crypto__append_bytes(mk_in, master_seed);
    core_crypto__append_bytes(mk_in, transformed);
    auto master_key = core_crypto__sha256_bytes(mk_in);
    ben::Array<int64_t> hk_in;
    core_crypto__append_bytes(hk_in, mk_in);
    hk_in.push_back(static_cast<int64_t>(1LL));
    auto hmac_key64 = core_crypto__sha512_bytes(hk_in);
    ben::Array<int64_t> hbk_in = ben::make_arr_or_tup(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
    core_crypto__append_bytes(hbk_in, hmac_key64);
    auto hdr_hmac_key = core_crypto__sha512_bytes(hbk_in);
    auto calc_hmac = core_crypto__hmac_sha256_bytes(hdr_hmac_key, header_bytes);
    if ((!core_vault___bytes_eq(calc_hmac, hdr_hmac))) {
      return __ben_try_err(ben::String("Incorrect master password or key file."));
    }
    ben::Array<int64_t> enc_blocks;
    int64_t bidx = static_cast<int64_t>(0LL);
    while ((pos < __ben_field_or_len(data))) {
      if (((pos + static_cast<int64_t>(36LL)) > __ben_field_or_len(data))) {
        return __ben_try_err(ben::String("Truncated KDBX 4 block."));
      }
      auto b_hmac = core_crypto__slice_bytes(data, pos, (pos + static_cast<int64_t>(32LL)));
      auto b_len = core_crypto__read_u32_le(data, (pos + static_cast<int64_t>(32LL)));
      pos += static_cast<int64_t>(36LL);
      if (((pos + b_len) > __ben_field_or_len(data))) {
        return __ben_try_err(ben::String("Truncated KDBX 4 block data."));
      }
      auto b_data = core_crypto__slice_bytes(data, pos, (pos + b_len));
      pos += b_len;
      ben::Array<int64_t> bk_in;
      core_crypto__push_u64_le(bk_in, bidx);
      core_crypto__append_bytes(bk_in, hmac_key64);
      auto bk = core_crypto__sha512_bytes(bk_in);
      ben::Array<int64_t> msg_in;
      core_crypto__push_u64_le(msg_in, bidx);
      core_crypto__push_u32_le(msg_in, b_len);
      core_crypto__append_bytes(msg_in, b_data);
      if ((!core_vault___bytes_eq(core_crypto__hmac_sha256_bytes(bk, msg_in), b_hmac))) {
        return __ben_try_err(ben::String("Vault payload HMAC verification failed."));
      }
      if ((b_len == static_cast<int64_t>(0LL))) {
        break;
      }
      core_crypto__append_bytes(enc_blocks, b_data);
      bidx += static_cast<int64_t>(1LL);
    }
    ben::Array<int64_t> dec_bytes;
    if (is_chacha) {
      dec_bytes = core_crypto__chacha20_xor(master_key, enc_iv, static_cast<int64_t>(0LL), enc_blocks);
    } else {
      dec_bytes = core_crypto__aes256_cbc_crypt(false, master_key, enc_iv, enc_blocks);
    }
    if (dec_bytes.empty()) {
      return __ben_try_err(ben::String("Failed to decrypt vault payload."));
    }
    if (comp_gzip) {
      plain_payload = core_crypto__gzip_decompress(dec_bytes);
    } else {
      plain_payload = ben::move(dec_bytes);
    }
    int64_t ipos = static_cast<int64_t>(0LL);
    while ((ipos < __ben_field_or_len(plain_payload))) {
      auto ifid = (plain_payload[ipos] & static_cast<int64_t>(255LL));
      ipos += static_cast<int64_t>(1LL);
      if (((ipos + static_cast<int64_t>(4LL)) > __ben_field_or_len(plain_payload))) {
        break;
      }
      auto iflen = core_crypto__read_u32_le(plain_payload, ipos);
      ipos += static_cast<int64_t>(4LL);
      if (((ipos + iflen) > __ben_field_or_len(plain_payload))) {
        break;
      }
      auto ifval = core_crypto__slice_bytes(plain_payload, ipos, (ipos + iflen));
      ipos += iflen;
      if ((ifid == static_cast<int64_t>(0LL))) {
        break;
      } else {
        if (((ifid == static_cast<int64_t>(1LL)) && (iflen >= static_cast<int64_t>(4LL)))) {
          inner_chacha = (core_crypto__read_u32_le(ifval, static_cast<int64_t>(0LL)) == static_cast<int64_t>(3LL));
        } else {
          if ((ifid == static_cast<int64_t>(2LL))) {
            inner_stream_key = ifval;
          }
        }
      }
    }
    plain_payload = core_crypto__slice_bytes(plain_payload, ipos, __ben_field_or_len(plain_payload));
  } else {
    auto transformed = core_crypto__aes_kdf_rounds(comp_key, transform_seed_v3, kdf_rounds_v3);
    ben::Array<int64_t> mk_in;
    core_crypto__append_bytes(mk_in, master_seed);
    core_crypto__append_bytes(mk_in, transformed);
    auto master_key = core_crypto__sha256_bytes(mk_in);
    auto enc_all = core_crypto__slice_bytes(data, header_end, __ben_field_or_len(data));
    auto dec_all = core_crypto__aes256_cbc_crypt(false, master_key, enc_iv, enc_all);
    if ((__ben_field_or_len(dec_all) < static_cast<int64_t>(32LL))) {
      return __ben_try_err(ben::String("Incorrect master password or key file."));
    }
    auto start_got = core_crypto__slice_bytes(dec_all, static_cast<int64_t>(0LL), static_cast<int64_t>(32LL));
    if (((!stream_start_v3.empty()) && (!core_vault___bytes_eq(start_got, stream_start_v3)))) {
      return __ben_try_err(ben::String("Incorrect master password or key file."));
    }
    int64_t bpos = static_cast<int64_t>(32LL);
    ben::Array<int64_t> raw_gz;
    while (((bpos + static_cast<int64_t>(40LL)) <= __ben_field_or_len(dec_all))) {
      auto blen = core_crypto__read_u32_le(dec_all, (bpos + static_cast<int64_t>(36LL)));
      bpos += static_cast<int64_t>(40LL);
      if ((blen == static_cast<int64_t>(0LL))) {
        break;
      }
      if (((bpos + blen) > __ben_field_or_len(dec_all))) {
        break;
      }
      core_crypto__append_bytes(raw_gz, core_crypto__slice_bytes(dec_all, bpos, (bpos + blen)));
      bpos += blen;
    }
    if (comp_gzip) {
      plain_payload = core_crypto__gzip_decompress(raw_gz);
    } else {
      plain_payload = ben::move(raw_gz);
    }
    inner_chacha = (stream_id_v3 == static_cast<int64_t>(3LL));
    inner_stream_key = ben::move(stream_key_v3);
  }
  BEN_TRACE_LINE(886);
  auto xml_str = core_crypto__str_from_bytes(plain_payload);
  BEN_TRACE_LINE(887);
  if ((!ben::contains_any(xml_str, ben::String("<KeePassFile")))) {
    return __ben_try_err(ben::String("Decrypted vault payload is not valid KeePass XML."));
  }
  BEN_TRACE_LINE(890);
  auto v = Vault{path, password, keyfile_path.trim(), ben::move(kf_bytes), ben::String(""), ben::String(""), ben::String(""), ben::String(""), true, {}, {}, {}, {}, false, false};
  BEN_TRACE_LINE(907);
  core_vault___parse_inner_xml(v, xml_str, inner_chacha, inner_stream_key);
  BEN_TRACE_LINE(908);
  if (v.name.empty()) {
    auto base = fs__basename(path);
    if (ben::str_ends_with(base, ben::String(".kdbx"))) {
      v.name = ben::ben_slice(base, static_cast<int64_t>(0LL), (__ben_field_or_len(base) - static_cast<int64_t>(5LL)));
    } else {
      v.name = ben::move(base);
    }
  }
  BEN_TRACE_LINE(914);
  return v;
}

ben::String core_vault___serialize_entry_xml(StreamCipher& sc, const Entry& e, bool include_hist) {
  BEN_TRACE_FN("core_vault___serialize_entry_xml", "src/core_vault.ben", 916);
  BEN_TRACE_LINE(917);
  auto out = ben::String("<Entry>\n");
  BEN_TRACE_LINE(918);
  out += (ben::String("<UUID>") + ben::to_str(core_vault___uuid_to_b64(e.uuid)) + ben::String("</UUID>\n"));
  BEN_TRACE_LINE(919);
  out += (ben::String("<IconID>") + ben::to_str(e.icon_id) + ben::String("</IconID>\n"));
  BEN_TRACE_LINE(920);
  auto tags = e.tags;
  BEN_TRACE_LINE(921);
  if (e.favorite) {
    auto has_fav = false;
    { auto __ben_iter = tags;
    for (const auto& t : __ben_iter) {
      if ((t.to_lower() == ben::String("favorite"))) {
        has_fav = true;
      }
    } }
    if ((!has_fav)) {
      tags.push_back(ben::String("favorite"));
    }
  }
  BEN_TRACE_LINE(928);
  out += (ben::String("<Tags>") + ben::to_str(core_vault___xml_escape(ben::str_join(tags, ben::String(";")))) + ben::String("</Tags>\n"));
  BEN_TRACE_LINE(929);
  out += ben::String("<Times>\n");
  BEN_TRACE_LINE(930);
  out += (ben::String("<CreationTime>") + ben::to_str(core_vault___encode_kdbx4_time(e.created_secs)) + ben::String("</CreationTime>\n"));
  BEN_TRACE_LINE(931);
  out += (ben::String("<LastModificationTime>") + ben::to_str(core_vault___encode_kdbx4_time(e.modified_secs)) + ben::String("</LastModificationTime>\n"));
  BEN_TRACE_LINE(932);
  out += (ben::String("<LastAccessTime>") + ben::to_str(core_vault___encode_kdbx4_time(e.modified_secs)) + ben::String("</LastAccessTime>\n"));
  BEN_TRACE_LINE(933);
  out += (ben::String("<LocationChanged>") + ben::to_str(core_vault___encode_kdbx4_time(e.location_changed_secs)) + ben::String("</LocationChanged>\n"));
  BEN_TRACE_LINE(934);
  auto exp_str = ben::String("False");
  BEN_TRACE_LINE(935);
  if (e.expires) {
    exp_str = ben::String("True");
  }
  BEN_TRACE_LINE(937);
  out += (ben::String("<Expires>") + ben::to_str(exp_str) + ben::String("</Expires>\n"));
  BEN_TRACE_LINE(938);
  out += (ben::String("<ExpiryTime>") + ben::to_str(core_vault___encode_kdbx4_time(e.expiry_secs)) + ben::String("</ExpiryTime>\n"));
  BEN_TRACE_LINE(939);
  out += ben::String("</Times>\n");
  BEN_TRACE_LINE(941);
  out += (ben::String("<String><Key>Title</Key><Value>") + ben::to_str(core_vault___xml_escape(e.title)) + ben::String("</Value></String>\n"));
  BEN_TRACE_LINE(942);
  out += (ben::String("<String><Key>UserName</Key><Value>") + ben::to_str(core_vault___xml_escape(e.username)) + ben::String("</Value></String>\n"));
  BEN_TRACE_LINE(943);
  auto pw_enc = core_crypto__base64_encode_bytes(core_crypto__stream_cipher_xor(sc, core_crypto__bytes_from_str(e.password)));
  BEN_TRACE_LINE(944);
  out += (ben::String("<String><Key>Password</Key><Value Protected=\"True\">") + ben::to_str(pw_enc) + ben::String("</Value></String>\n"));
  BEN_TRACE_LINE(945);
  out += (ben::String("<String><Key>URL</Key><Value>") + ben::to_str(core_vault___xml_escape(e.url)) + ben::String("</Value></String>\n"));
  BEN_TRACE_LINE(946);
  out += (ben::String("<String><Key>Notes</Key><Value>") + ben::to_str(core_vault___xml_escape(e.notes)) + ben::String("</Value></String>\n"));
  BEN_TRACE_LINE(947);
  if ((!e.totp_uri.empty())) {
    auto otp_enc = core_crypto__base64_encode_bytes(core_crypto__stream_cipher_xor(sc, core_crypto__bytes_from_str(e.totp_uri)));
    out += (ben::String("<String><Key>otp</Key><Value Protected=\"True\">") + ben::to_str(otp_enc) + ben::String("</Value></String>\n"));
  }
  BEN_TRACE_LINE(950);
  { auto __ben_iter = e.custom_fields;
  for (const auto& cf : __ben_iter) {
    if (cf.is_protected) {
      auto cv_enc = core_crypto__base64_encode_bytes(core_crypto__stream_cipher_xor(sc, core_crypto__bytes_from_str(cf.value)));
      out += (ben::String("<String><Key>") + ben::to_str(core_vault___xml_escape(cf.key)) + ben::String("</Key><Value Protected=\"True\">") + ben::to_str(cv_enc) + ben::String("</Value></String>\n"));
    } else {
      out += (ben::String("<String><Key>") + ben::to_str(core_vault___xml_escape(cf.key)) + ben::String("</Key><Value>") + ben::to_str(core_vault___xml_escape(cf.value)) + ben::String("</Value></String>\n"));
    }
  } }
  BEN_TRACE_LINE(957);
  auto at_en = ben::String("True");
  BEN_TRACE_LINE(958);
  if ((!e.autotype_enabled)) {
    at_en = ben::String("False");
  }
  BEN_TRACE_LINE(960);
  out += (ben::String("<AutoType><Enabled>") + ben::to_str(at_en) + ben::String("</Enabled><DefaultSequence>") + ben::to_str(core_vault___xml_escape(e.autotype_sequence)) + ben::String("</DefaultSequence>"));
  BEN_TRACE_LINE(961);
  if ((!e.autotype_window.empty())) {
    out += (ben::String("<Association><Window>") + ben::to_str(core_vault___xml_escape(e.autotype_window)) + ben::String("</Window><KeystrokeSequence></KeystrokeSequence></Association>"));
  }
  BEN_TRACE_LINE(963);
  out += ben::String("</AutoType>\n");
  BEN_TRACE_LINE(965);
  if ((e.auto_submit || (!e.prev_parent_uuid.empty()))) {
    out += ben::String("<CustomData>\n");
    if (e.auto_submit) {
      out += ben::String("<Item><Key>Latch-Auto-Submit</Key><Value>true</Value></Item>\n");
    }
    if ((!e.prev_parent_uuid.empty())) {
      out += (ben::String("<Item><Key>Latch-Previous-Parent-Group</Key><Value>") + ben::to_str(core_vault___xml_escape(e.prev_parent_uuid)) + ben::String("</Value></Item>\n"));
    }
    out += ben::String("</CustomData>\n");
  }
  BEN_TRACE_LINE(973);
  if ((include_hist && (!e.history.empty()))) {
    out += ben::String("<History>\n");
    { auto __ben_iter = e.history;
    for (const auto& h : __ben_iter) {
      auto he = Entry{e.uuid, e.group_uuid, e.group_name, h.title, h.username, h.password, h.url, h.notes, h.tags, e.icon_id, false, h.totp_uri, true, ben::String(""), ben::String(""), false, h.custom_fields, e.created_secs, h.modified_secs, e.location_changed_secs, false, static_cast<int64_t>(0LL), false, ben::String(""), {}};
      out += core_vault___serialize_entry_xml(sc, he, false);
    } }
    out += ben::String("</History>\n");
  }
  BEN_TRACE_LINE(1006);
  out += ben::String("</Entry>\n");
  BEN_TRACE_LINE(1007);
  return out;
}

ben::String core_vault___serialize_group_xml(StreamCipher& sc, const Vault& v, const ben::String& grp_uuid) {
  BEN_TRACE_FN("core_vault___serialize_group_xml", "src/core_vault.ben", 1009);
  BEN_TRACE_LINE(1010);
  auto out = ben::String("");
  BEN_TRACE_LINE(1011);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if ((e.group_uuid == grp_uuid)) {
      out += core_vault___serialize_entry_xml(sc, e, true);
    }
  } }
  BEN_TRACE_LINE(1014);
  { auto __ben_iter = v.groups;
  for (const auto& g : __ben_iter) {
    if ((g.parent_uuid == grp_uuid)) {
      out += ben::String("<Group>\n");
      out += (ben::String("<UUID>") + ben::to_str(core_vault___uuid_to_b64(g.uuid)) + ben::String("</UUID>\n"));
      out += (ben::String("<Name>") + ben::to_str(core_vault___xml_escape(g.name)) + ben::String("</Name>\n"));
      out += (ben::String("<IconID>") + ben::to_str(g.icon_id) + ben::String("</IconID>\n"));
      out += (ben::String("<Times><LastModificationTime>") + ben::to_str(core_vault___encode_kdbx4_time(g.modified_secs)) + ben::String("</LastModificationTime></Times>\n"));
      out += core_vault___serialize_group_xml(sc, v, g.uuid);
      out += ben::String("</Group>\n");
    }
  } }
  BEN_TRACE_LINE(1023);
  return out;
}

ben::String core_vault___serialize_vault_xml(StreamCipher& sc, const Vault& v) {
  BEN_TRACE_FN("core_vault___serialize_vault_xml", "src/core_vault.ben", 1025);
  BEN_TRACE_LINE(1026);
  auto out = ben::String("<?xml version=\"1.0\" encoding=\"utf-8\" standalone=\"yes\"?>\n<KeePassFile>\n<Meta>\n");
  BEN_TRACE_LINE(1027);
  out += ben::String("<Generator>Latch-Ben</Generator>\n");
  BEN_TRACE_LINE(1028);
  out += (ben::String("<DatabaseName>") + ben::to_str(core_vault___xml_escape(v.name)) + ben::String("</DatabaseName>\n"));
  BEN_TRACE_LINE(1029);
  out += (ben::String("<DatabaseDescription>") + ben::to_str(core_vault___xml_escape(v.description)) + ben::String("</DatabaseDescription>\n"));
  BEN_TRACE_LINE(1030);
  auto rbe = ben::String("True");
  BEN_TRACE_LINE(1031);
  if ((!v.recyclebin_enabled)) {
    rbe = ben::String("False");
  }
  BEN_TRACE_LINE(1033);
  out += (ben::String("<RecycleBinEnabled>") + ben::to_str(rbe) + ben::String("</RecycleBinEnabled>\n"));
  BEN_TRACE_LINE(1034);
  if ((!v.recyclebin_uuid.empty())) {
    out += (ben::String("<RecycleBinUUID>") + ben::to_str(core_vault___uuid_to_b64(v.recyclebin_uuid)) + ben::String("</RecycleBinUUID>\n"));
  }
  BEN_TRACE_LINE(1036);
  if ((!v.associations.empty())) {
    ben::Array<ben::String> arr_items;
    { auto __ben_iter = v.associations;
    for (const auto& a : __ben_iter) {
      arr_items.push_back((ben::String("{\"id\":") + ben::to_str(core_json__q_str(a.id)) + ben::String(",\"key\":") + ben::to_str(core_json__q_str(a.key)) + ben::String(",\"created_at\":") + ben::to_str(core_json__q_str(a.created_at)) + ben::String("}")));
    } }
    auto assoc_json = (ben::String("[") + ben::to_str(ben::str_join(arr_items, ben::String(","))) + ben::String("]"));
    out += (ben::String("<CustomData><Item><Key>Latch-Browser-Associations</Key><Value>") + ben::to_str(core_vault___xml_escape(assoc_json)) + ben::String("</Value></Item></CustomData>\n"));
  }
  BEN_TRACE_LINE(1042);
  out += ben::String("</Meta>\n<Root>\n<Group>\n");
  BEN_TRACE_LINE(1043);
  out += (ben::String("<UUID>") + ben::to_str(core_vault___uuid_to_b64(v.root_uuid)) + ben::String("</UUID>\n"));
  BEN_TRACE_LINE(1044);
  out += (ben::String("<Name>") + ben::to_str(core_vault___xml_escape(v.name)) + ben::String("</Name>\n"));
  BEN_TRACE_LINE(1045);
  out += core_vault___serialize_group_xml(sc, v, v.root_uuid);
  BEN_TRACE_LINE(1046);
  out += ben::String("</Group>\n");
  BEN_TRACE_LINE(1047);
  if ((!v.deleted_objects.empty())) {
    out += ben::String("<DeletedObjects>\n");
    { auto __ben_iter = v.deleted_objects;
    for (const auto& d : __ben_iter) {
      out += (ben::String("<DeletedObject><UUID>") + ben::to_str(core_vault___uuid_to_b64(d.uuid)) + ben::String("</UUID><DeletionTime>") + ben::to_str(core_vault___encode_kdbx4_time(d.deletion_secs)) + ben::String("</DeletionTime></DeletedObject>\n"));
    } }
    out += ben::String("</DeletedObjects>\n");
  }
  BEN_TRACE_LINE(1052);
  out += ben::String("</Root>\n</KeePassFile>\n");
  BEN_TRACE_LINE(1053);
  return out;
}

void core_vault___push_tlv4(ben::Array<int64_t>& out, int64_t id, const ben::Array<int64_t>& val) {
  BEN_TRACE_FN("core_vault___push_tlv4", "src/core_vault.ben", 1055);
  BEN_TRACE_LINE(1056);
  out.push_back((id & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(1057);
  core_crypto__push_u32_le(out, __ben_field_or_len(val));
  BEN_TRACE_LINE(1058);
  core_crypto__append_bytes(out, val);
  BEN_TRACE_LINE(1059);
  ben::Unit{};
}

void core_vault___push_vd_entry(ben::Array<int64_t>& vd, int64_t vtype, const ben::String& key, const ben::Array<int64_t>& val) {
  BEN_TRACE_FN("core_vault___push_vd_entry", "src/core_vault.ben", 1061);
  BEN_TRACE_LINE(1062);
  vd.push_back((vtype & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(1063);
  auto kb = core_crypto__bytes_from_str(key);
  BEN_TRACE_LINE(1064);
  core_crypto__push_u32_le(vd, __ben_field_or_len(kb));
  BEN_TRACE_LINE(1065);
  core_crypto__append_bytes(vd, kb);
  BEN_TRACE_LINE(1066);
  core_crypto__push_u32_le(vd, __ben_field_or_len(val));
  BEN_TRACE_LINE(1067);
  core_crypto__append_bytes(vd, val);
  BEN_TRACE_LINE(1068);
  ben::Unit{};
}

ben::Result<ben::Unit, AppError> core_vault__vault_save(Vault& v) {
  BEN_TRACE_FN("core_vault__vault_save", "src/core_vault.ben", 1071);
  BEN_TRACE_LINE(1072);
  if (v.sample_mode) {
    v.dirty = false;
    return ben::Unit{};
  }
  BEN_TRACE_LINE(1075);
  if (v.path.empty()) {
    return __ben_try_err(ben::String("vault has no file path"));
  }
  BEN_TRACE_LINE(1077);
  auto has_pw = (!v.password.empty());
  BEN_TRACE_LINE(1078);
  if (((!has_pw) && v.keyfile_bytes.empty())) {
    return __ben_try_err(ben::String("vault has no master credentials"));
  }
  BEN_TRACE_LINE(1081);
  auto master_seed = core_crypto__random_bytes(static_cast<int64_t>(32LL));
  BEN_TRACE_LINE(1082);
  auto enc_iv = core_crypto__random_bytes(static_cast<int64_t>(12LL));
  BEN_TRACE_LINE(1083);
  auto kdf_salt = core_crypto__random_bytes(static_cast<int64_t>(32LL));
  BEN_TRACE_LINE(1084);
  auto inner_key = core_crypto__random_bytes(static_cast<int64_t>(64LL));
  BEN_TRACE_LINE(1087);
  ben::Array<int64_t> vd = ben::make_arr_or_tup(static_cast<int64_t>(0x00LL), static_cast<int64_t>(0x01LL));
  BEN_TRACE_LINE(1088);
  core_vault___push_vd_entry(vd, static_cast<int64_t>(0x42LL), ben::String("$UUID"), core_vault___argon2id_kdf_uuid());
  BEN_TRACE_LINE(1089);
  core_vault___push_vd_entry(vd, static_cast<int64_t>(0x42LL), ben::String("S"), kdf_salt);
  BEN_TRACE_LINE(1090);
  ben::Array<int64_t> p_b;
  BEN_TRACE_LINE(1091);
  core_crypto__push_u32_le(p_b, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(1092);
  core_vault___push_vd_entry(vd, static_cast<int64_t>(0x04LL), ben::String("P"), p_b);
  BEN_TRACE_LINE(1093);
  ben::Array<int64_t> m_b;
  BEN_TRACE_LINE(1094);
  core_crypto__push_u64_le(m_b, ((static_cast<int64_t>(64LL) * static_cast<int64_t>(1024LL)) * static_cast<int64_t>(1024LL)));
  BEN_TRACE_LINE(1095);
  core_vault___push_vd_entry(vd, static_cast<int64_t>(0x05LL), ben::String("M"), m_b);
  BEN_TRACE_LINE(1096);
  ben::Array<int64_t> i_b;
  BEN_TRACE_LINE(1097);
  core_crypto__push_u64_le(i_b, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(1098);
  core_vault___push_vd_entry(vd, static_cast<int64_t>(0x05LL), ben::String("I"), i_b);
  BEN_TRACE_LINE(1099);
  ben::Array<int64_t> v_b;
  BEN_TRACE_LINE(1100);
  core_crypto__push_u32_le(v_b, static_cast<int64_t>(19LL));
  BEN_TRACE_LINE(1101);
  core_vault___push_vd_entry(vd, static_cast<int64_t>(0x04LL), ben::String("V"), v_b);
  BEN_TRACE_LINE(1102);
  vd.push_back(static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1104);
  ben::Array<int64_t> hdr;
  BEN_TRACE_LINE(1105);
  core_crypto__push_u32_le(hdr, static_cast<int64_t>(0x9aa2d903LL));
  BEN_TRACE_LINE(1106);
  core_crypto__push_u32_le(hdr, static_cast<int64_t>(0xb54bfb67LL));
  BEN_TRACE_LINE(1107);
  core_crypto__push_u16_le(hdr, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1108);
  core_crypto__push_u16_le(hdr, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(1109);
  core_vault___push_tlv4(hdr, static_cast<int64_t>(2LL), core_vault___chacha20_cipher_uuid());
  BEN_TRACE_LINE(1110);
  ben::Array<int64_t> comp_b;
  BEN_TRACE_LINE(1111);
  core_crypto__push_u32_le(comp_b, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1112);
  core_vault___push_tlv4(hdr, static_cast<int64_t>(3LL), comp_b);
  BEN_TRACE_LINE(1113);
  core_vault___push_tlv4(hdr, static_cast<int64_t>(4LL), master_seed);
  BEN_TRACE_LINE(1114);
  core_vault___push_tlv4(hdr, static_cast<int64_t>(7LL), enc_iv);
  BEN_TRACE_LINE(1115);
  core_vault___push_tlv4(hdr, static_cast<int64_t>(11LL), vd);
  BEN_TRACE_LINE(1116);
  core_vault___push_tlv4(hdr, static_cast<int64_t>(0LL), {});
  BEN_TRACE_LINE(1118);
  auto comp_key = core_vault___composite_key(v.password, v.keyfile_bytes, has_pw);
  BEN_TRACE_LINE(1119);
  auto transformed = core_crypto__argon2_derive(ben::String("ARGON2ID"), comp_key, kdf_salt, static_cast<int64_t>(3LL), static_cast<int64_t>(65536LL), static_cast<int64_t>(2LL), static_cast<int64_t>(32LL));
  BEN_TRACE_LINE(1120);
  if ((__ben_field_or_len(transformed) != static_cast<int64_t>(32LL))) {
    return __ben_try_err(ben::String("Argon2id key derivation failed"));
  }
  BEN_TRACE_LINE(1123);
  ben::Array<int64_t> mk_in;
  BEN_TRACE_LINE(1124);
  core_crypto__append_bytes(mk_in, master_seed);
  BEN_TRACE_LINE(1125);
  core_crypto__append_bytes(mk_in, transformed);
  BEN_TRACE_LINE(1126);
  auto master_key = core_crypto__sha256_bytes(mk_in);
  BEN_TRACE_LINE(1127);
  ben::Array<int64_t> hk_in;
  BEN_TRACE_LINE(1128);
  core_crypto__append_bytes(hk_in, mk_in);
  BEN_TRACE_LINE(1129);
  hk_in.push_back(static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1130);
  auto hmac_key64 = core_crypto__sha512_bytes(hk_in);
  BEN_TRACE_LINE(1132);
  auto hdr_sha = core_crypto__sha256_bytes(hdr);
  BEN_TRACE_LINE(1133);
  ben::Array<int64_t> hbk_in = ben::make_arr_or_tup(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  BEN_TRACE_LINE(1134);
  core_crypto__append_bytes(hbk_in, hmac_key64);
  BEN_TRACE_LINE(1135);
  auto hdr_hmac_key = core_crypto__sha512_bytes(hbk_in);
  BEN_TRACE_LINE(1136);
  auto hdr_hmac = core_crypto__hmac_sha256_bytes(hdr_hmac_key, hdr);
  BEN_TRACE_LINE(1139);
  auto sc = core_crypto__stream_cipher_new(true, inner_key);
  BEN_TRACE_LINE(1140);
  auto xml_str = core_vault___serialize_vault_xml(sc, v);
  BEN_TRACE_LINE(1141);
  ben::Array<int64_t> inner_plain;
  BEN_TRACE_LINE(1142);
  ben::Array<int64_t> sid_b;
  BEN_TRACE_LINE(1143);
  core_crypto__push_u32_le(sid_b, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(1144);
  core_vault___push_tlv4(inner_plain, static_cast<int64_t>(1LL), sid_b);
  BEN_TRACE_LINE(1145);
  core_vault___push_tlv4(inner_plain, static_cast<int64_t>(2LL), inner_key);
  BEN_TRACE_LINE(1146);
  core_vault___push_tlv4(inner_plain, static_cast<int64_t>(0LL), {});
  BEN_TRACE_LINE(1147);
  core_crypto__append_bytes(inner_plain, core_crypto__bytes_from_str(xml_str));
  BEN_TRACE_LINE(1149);
  auto gz_payload = core_crypto__gzip_compress(inner_plain);
  BEN_TRACE_LINE(1150);
  auto enc_payload = core_crypto__chacha20_xor(master_key, enc_iv, static_cast<int64_t>(0LL), gz_payload);
  BEN_TRACE_LINE(1153);
  ben::Array<int64_t> file_bytes;
  BEN_TRACE_LINE(1154);
  core_crypto__append_bytes(file_bytes, hdr);
  BEN_TRACE_LINE(1155);
  core_crypto__append_bytes(file_bytes, hdr_sha);
  BEN_TRACE_LINE(1156);
  core_crypto__append_bytes(file_bytes, hdr_hmac);
  BEN_TRACE_LINE(1158);
  ben::Array<int64_t> bk0_in;
  BEN_TRACE_LINE(1159);
  core_crypto__push_u64_le(bk0_in, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1160);
  core_crypto__append_bytes(bk0_in, hmac_key64);
  BEN_TRACE_LINE(1161);
  auto bk0 = core_crypto__sha512_bytes(bk0_in);
  BEN_TRACE_LINE(1162);
  ben::Array<int64_t> msg0;
  BEN_TRACE_LINE(1163);
  core_crypto__push_u64_le(msg0, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1164);
  core_crypto__push_u32_le(msg0, __ben_field_or_len(enc_payload));
  BEN_TRACE_LINE(1165);
  core_crypto__append_bytes(msg0, enc_payload);
  BEN_TRACE_LINE(1166);
  auto b0_hmac = core_crypto__hmac_sha256_bytes(bk0, msg0);
  BEN_TRACE_LINE(1167);
  core_crypto__append_bytes(file_bytes, b0_hmac);
  BEN_TRACE_LINE(1168);
  core_crypto__push_u32_le(file_bytes, __ben_field_or_len(enc_payload));
  BEN_TRACE_LINE(1169);
  core_crypto__append_bytes(file_bytes, enc_payload);
  BEN_TRACE_LINE(1171);
  ben::Array<int64_t> bk1_in;
  BEN_TRACE_LINE(1172);
  core_crypto__push_u64_le(bk1_in, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1173);
  core_crypto__append_bytes(bk1_in, hmac_key64);
  BEN_TRACE_LINE(1174);
  auto bk1 = core_crypto__sha512_bytes(bk1_in);
  BEN_TRACE_LINE(1175);
  ben::Array<int64_t> msg1;
  BEN_TRACE_LINE(1176);
  core_crypto__push_u64_le(msg1, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1177);
  core_crypto__push_u32_le(msg1, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1178);
  auto b1_hmac = core_crypto__hmac_sha256_bytes(bk1, msg1);
  BEN_TRACE_LINE(1179);
  core_crypto__append_bytes(file_bytes, b1_hmac);
  BEN_TRACE_LINE(1180);
  core_crypto__push_u32_le(file_bytes, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1182);
  auto res = core_security__write_bytes_atomic_private(v.path, file_bytes);
  BEN_TRACE_LINE(1183);
  if ((!static_cast<bool>(res))) {
    return __ben_try_err((ben::String("Failed to save vault to ") + ben::to_str(v.path)));
  }
  BEN_TRACE_LINE(1185);
  v.dirty = false;
  BEN_TRACE_LINE(1186);
  return ben::Unit{};
}

ben::Result<Vault, AppError> core_vault__vault_create(const ben::String& path, const ben::String& name, const ben::String& password, const ben::String& keyfile_path) {
  BEN_TRACE_FN("core_vault__vault_create", "src/core_vault.ben", 1189);
  BEN_TRACE_LINE(1190);
  ben::Array<int64_t> kf_bytes;
  BEN_TRACE_LINE(1191);
  if ((!keyfile_path.trim().empty())) {
    ben::Array<int64_t> empty_b;
    kf_bytes = ben::or_else(core_security__read_file_bytes(keyfile_path.trim()), empty_b);
    if (kf_bytes.empty()) {
      return __ben_try_err((ben::String("Couldn't read keyfile: ") + ben::to_str(keyfile_path)));
    }
  }
  BEN_TRACE_LINE(1196);
  if ((password.empty() && kf_bytes.empty())) {
    return __ben_try_err(ben::String("Provide a master password, a key file, or both."));
  }
  BEN_TRACE_LINE(1199);
  auto vname = name.trim();
  BEN_TRACE_LINE(1200);
  if (vname.empty()) {
    vname = ben::String("Personal Vault");
  }
  BEN_TRACE_LINE(1202);
  auto root_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1203);
  auto rb_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1204);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(1206);
  ben::Array<Group> groups = ben::make_arr_or_tup(Group{core_crypto__new_uuid(), root_u, ben::String("General"), static_cast<int64_t>(48LL), false, now_s}, Group{core_crypto__new_uuid(), root_u, ben::String("Internet"), static_cast<int64_t>(1LL), false, now_s}, Group{core_crypto__new_uuid(), root_u, ben::String("Email"), static_cast<int64_t>(19LL), false, now_s}, Group{core_crypto__new_uuid(), root_u, ben::String("Banking"), static_cast<int64_t>(37LL), false, now_s}, Group{core_crypto__new_uuid(), root_u, ben::String("Work"), static_cast<int64_t>(43LL), false, now_s}, Group{rb_u, root_u, ben::String("Recycle Bin"), static_cast<int64_t>(43LL), true, now_s});
  BEN_TRACE_LINE(1215);
  auto v = Vault{path, password, keyfile_path.trim(), ben::move(kf_bytes), ben::move(vname), ben::String("Created by Latch"), ben::move(root_u), ben::move(rb_u), true, ben::move(groups), {}, {}, {}, true, false};
  BEN_TRACE_LINE(1232);
  auto sv = core_vault__vault_save(v);
  BEN_TRACE_LINE(1233);
  if ((!static_cast<bool>(sv))) {
    return __ben_try_err(__ben_field_or_msg(ben::RsValue::field_or_error(sv)));
  }
  BEN_TRACE_LINE(1235);
  return v;
}

Entry core_vault___mk_sample_entry(const ben::String& title, const ben::String& user, const ben::String& pw, const ben::String& url, const ben::String& notes, const ben::String& otp, const ben::Array<ben::String>& tags, int64_t icon, const ben::String& grp_u, const ben::String& grp_n, bool fav) {
  BEN_TRACE_FN("core_vault___mk_sample_entry", "src/core_vault.ben", 1237);
  BEN_TRACE_LINE(1238);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(1239);
  return Entry{core_crypto__new_uuid(), grp_u, grp_n, title, user, pw, url, notes, tags, icon, fav, otp, true, ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}"), (ben::String("*") + ben::to_str(title) + ben::String("*")), false, {}, (now_s - static_cast<int64_t>(86400LL)), now_s, now_s, false, static_cast<int64_t>(0LL), false, ben::String(""), {}};
}

Vault core_vault__vault_sample() {
  BEN_TRACE_FN("core_vault__vault_sample", "src/core_vault.ben", 1267);
  BEN_TRACE_LINE(1268);
  auto root_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1269);
  auto g_dev_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1270);
  auto g_mail_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1271);
  auto g_bank_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1272);
  auto g_net_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1273);
  auto g_rb_u = core_crypto__new_uuid();
  BEN_TRACE_LINE(1274);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(1276);
  auto groups = ben::make_arr_or_tup(Group{g_dev_u, root_u, ben::String("Developer"), static_cast<int64_t>(30LL), false, now_s}, Group{g_mail_u, root_u, ben::String("Email"), static_cast<int64_t>(19LL), false, now_s}, Group{g_bank_u, root_u, ben::String("Finance"), static_cast<int64_t>(37LL), false, now_s}, Group{g_net_u, root_u, ben::String("Internet"), static_cast<int64_t>(1LL), false, now_s}, Group{g_rb_u, root_u, ben::String("Recycle Bin"), static_cast<int64_t>(43LL), true, now_s});
  BEN_TRACE_LINE(1284);
  auto gh = core_vault___mk_sample_entry(ben::String("GitHub"), ben::String("benwbooth"), ben::String("K9#mP2vX!qL8nR4$tW7z"), ben::String("https://github.com/login"), ben::String("Primary developer account. Hardware security keys registered as backup."), ben::String("otpauth://totp/GitHub:benwbooth?secret=JBSWY3DPEHPK3PXP&issuer=GitHub"), ben::make_arr_or_tup(ben::String("favorite"), ben::String("dev"), ben::String("2fa")), static_cast<int64_t>(30LL), g_dev_u, ben::String("Developer"), true);
  BEN_TRACE_LINE(1285);
  gh.history.push_back(HistoryItem{core_vault___fmt_iso((now_s - static_cast<int64_t>(604800LL))), (now_s - static_cast<int64_t>(604800LL)), ben::String("GitHub"), ben::String("benwbooth"), ben::String("OldPass#2025!x9Q2"), ben::String("https://github.com/login"), ben::String("Initial GitHub credentials"), ben::String("otpauth://totp/GitHub:benwbooth?secret=JBSWY3DPEHPK3PXP&issuer=GitHub"), ben::make_arr_or_tup(ben::String("favorite"), ben::String("dev")), {}});
  BEN_TRACE_LINE(1298);
  auto entries = ben::make_arr_or_tup(ben::move(gh), core_vault___mk_sample_entry(ben::String("Cloudflare"), ben::String("ben@booth.dev"), ben::String("V4@rT8kN!wY2bM6#cJ9p"), ben::String("https://dash.cloudflare.com"), ben::String("DNS & R2 bucket management for personal projects."), ben::String("otpauth://totp/Cloudflare:ben@booth.dev?secret=GEZDGNBVGY3TQOJQ&issuer=Cloudflare"), ben::make_arr_or_tup(ben::String("dev"), ben::String("cloud"), ben::String("2fa")), static_cast<int64_t>(1LL), g_dev_u, ben::String("Developer"), false), core_vault___mk_sample_entry(ben::String("Tailscale"), ben::String("ben@booth.dev"), ben::String("Acorn-Cedar-Harbor742-Lantern-Moss-Quartz"), ben::String("https://login.tailscale.com"), ben::String("Mesh VPN tailnet admin console."), ben::String(""), ben::make_arr_or_tup(ben::String("dev"), ben::String("infra")), static_cast<int64_t>(3LL), g_dev_u, ben::String("Developer"), false), core_vault___mk_sample_entry(ben::String("Fastmail"), ben::String("ben@fastmail.com"), ben::String("Z7!pQ3xF#nL9mD2@kV5w"), ben::String("https://app.fastmail.com"), ben::String("Main personal email + CalDAV/CardDAV app password for Almanac."), ben::String("otpauth://totp/Fastmail:ben@fastmail.com?secret=MFRGGZDFMZTWQ2LK&issuer=Fastmail"), ben::make_arr_or_tup(ben::String("favorite"), ben::String("email"), ben::String("2fa")), static_cast<int64_t>(19LL), g_mail_u, ben::String("Email"), true), core_vault___mk_sample_entry(ben::String("Vanguard"), ben::String("ben_invest"), ben::String("H6$jK9mN2#pR5vT8!wX3"), ben::String("https://investor.vanguard.com"), ben::String("Retirement & brokerage accounts."), ben::String(""), ben::make_arr_or_tup(ben::String("favorite"), ben::String("finance")), static_cast<int64_t>(37LL), g_bank_u, ben::String("Finance"), true), core_vault___mk_sample_entry(ben::String("NixOS Discourse"), ben::String("benwbooth"), ben::String("R2#tY5uI8!oP3aS6$dF9"), ben::String("https://discourse.nixos.org"), ben::String("Community forum login."), ben::String(""), [&]() { auto _v0 = ben::String("linux"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }(), static_cast<int64_t>(1LL), g_net_u, ben::String("Internet"), false), core_vault___mk_sample_entry(ben::String("Home Router (OPNsense)"), ben::String("root"), ben::String("B8@nM4qW!eR7tY2#uI5o"), ben::String("https://192.168.1.1"), ben::String("Primary gateway & WireGuard endpoint."), ben::String(""), ben::make_arr_or_tup(ben::String("home"), ben::String("network")), static_cast<int64_t>(3LL), g_net_u, ben::String("Internet"), false));
  BEN_TRACE_LINE(1308);
  return Vault{ben::String(""), ben::String(""), ben::String(""), {}, ben::String("Personal Vault"), ben::String("Latch sample vault"), ben::move(root_u), ben::move(g_rb_u), true, ben::move(groups), ben::move(entries), {}, {}, false, true};
}

ben::String core_vault__vault_database_hash(const Vault& v) {
  BEN_TRACE_FN("core_vault__vault_database_hash", "src/core_vault.ben", 1326);
  BEN_TRACE_LINE(1327);
  return core_crypto__bytes_to_hex(core_crypto__sha256_bytes(core_crypto__str_to_uuid_bytes(v.root_uuid)));
}

ben::String core_vault__vault_group_name(const Vault& v, const ben::String& grp_uuid) {
  BEN_TRACE_FN("core_vault__vault_group_name", "src/core_vault.ben", 1329);
  BEN_TRACE_LINE(1330);
  if (((grp_uuid == v.root_uuid) || grp_uuid.empty())) {
    return v.name;
  }
  BEN_TRACE_LINE(1332);
  { auto __ben_iter = v.groups;
  for (const auto& g : __ben_iter) {
    if ((g.uuid == grp_uuid)) {
      return g.name;
    }
  } }
  BEN_TRACE_LINE(1335);
  return ben::String("Vault");
}

int64_t core_vault__vault_group_entry_count(const Vault& v, const ben::String& grp_uuid) {
  BEN_TRACE_FN("core_vault__vault_group_entry_count", "src/core_vault.ben", 1337);
  BEN_TRACE_LINE(1338);
  int64_t n = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1339);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if ((e.group_uuid == grp_uuid)) {
      n += static_cast<int64_t>(1LL);
    }
  } }
  BEN_TRACE_LINE(1342);
  return n;
}

ben::Option<Entry> core_vault__vault_find_entry(const Vault& v, const ben::String& query) {
  BEN_TRACE_FN("core_vault__vault_find_entry", "src/core_vault.ben", 1344);
  BEN_TRACE_LINE(1345);
  auto q = query.trim();
  BEN_TRACE_LINE(1346);
  if (q.empty()) {
    return ben::None;
  }
  BEN_TRACE_LINE(1348);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if ((e.uuid == q)) {
      return ben::some(e);
    }
  } }
  BEN_TRACE_LINE(1351);
  auto ql = q.to_lower();
  BEN_TRACE_LINE(1352);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if (((!e.in_recycle_bin) && (e.title.to_lower() == ql))) {
      return ben::some(e);
    }
  } }
  BEN_TRACE_LINE(1355);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if ((!e.in_recycle_bin)) {
      auto hay = (ben::to_str(e.title) + ben::String(" ") + ben::to_str(e.username) + ben::String(" ") + ben::to_str(e.url) + ben::String(" ") + ben::to_str(ben::str_join(e.tags, ben::String(" ")))).to_lower();
      if (ben::contains_any(hay, ql)) {
        return ben::some(e);
      }
    }
  } }
  BEN_TRACE_LINE(1360);
  return ben::None;
}

ben::Array<Entry> core_vault__vault_search(const Vault& v, const ben::String& query) {
  BEN_TRACE_FN("core_vault__vault_search", "src/core_vault.ben", 1362);
  BEN_TRACE_LINE(1363);
  auto q = query.trim().to_lower();
  BEN_TRACE_LINE(1364);
  ben::Array<Entry> out;
  BEN_TRACE_LINE(1365);
  auto toks = ben::str_split(q, ben::String(" "));
  BEN_TRACE_LINE(1366);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if (e.in_recycle_bin) {
      continue;
    }
    if (q.empty()) {
      out.push_back(e);
      continue;
    }
    auto hay = (ben::to_str(e.title) + ben::String(" ") + ben::to_str(e.username) + ben::String(" ") + ben::to_str(e.url) + ben::String(" ") + ben::to_str(e.notes) + ben::String(" ") + ben::to_str(ben::str_join(e.tags, ben::String(" ")))).to_lower();
    auto ok = true;
    { auto __ben_iter = toks;
    for (const auto& tk : __ben_iter) {
      auto t = tk.trim();
      if (((!t.empty()) && (!ben::contains_any(hay, t)))) {
        ok = false;
        break;
      }
    } }
    if (ok) {
      out.push_back(e);
    }
  } }
  BEN_TRACE_LINE(1381);
  return out;
}

ben::Option<TotpCode> core_vault__vault_entry_totp(const Entry& e) {
  BEN_TRACE_FN("core_vault__vault_entry_totp", "src/core_vault.ben", 1383);
  BEN_TRACE_LINE(1384);
  if (e.totp_uri.trim().empty()) {
    return ben::None;
  }
  BEN_TRACE_LINE(1386);
  auto res = core_totp__parse_totp_uri(e.totp_uri);
  BEN_TRACE_LINE(1387);
  if (static_cast<bool>(res)) {
    return ben::some(core_totp__generate_now(res.unwrap()));
  }
  BEN_TRACE_LINE(1389);
  return ben::None;
}

ben::Result<Group, AppError> core_vault__vault_create_group(Vault& v, const ben::String& name, const ben::String& parent_uuid) {
  BEN_TRACE_FN("core_vault__vault_create_group", "src/core_vault.ben", 1391);
  BEN_TRACE_LINE(1392);
  auto trimmed = name.trim();
  BEN_TRACE_LINE(1393);
  if (trimmed.empty()) {
    return __ben_try_err(ben::String("Group name cannot be empty."));
  }
  BEN_TRACE_LINE(1395);
  auto pu = parent_uuid;
  BEN_TRACE_LINE(1396);
  if (pu.empty()) {
    pu = v.root_uuid;
  }
  BEN_TRACE_LINE(1398);
  auto g = Group{core_crypto__new_uuid(), ben::move(pu), ben::move(trimmed), static_cast<int64_t>(48LL), false, ben::time_unix_secs()};
  BEN_TRACE_LINE(1406);
  v.groups.push_back(g);
  BEN_TRACE_LINE(1407);
  v.dirty = true;
  BEN_TRACE_LINE(1408);
  return g;
}

Entry core_vault__vault_add_entry(Vault& v, const Entry& e_in) {
  BEN_TRACE_FN("core_vault__vault_add_entry", "src/core_vault.ben", 1410);
  BEN_TRACE_LINE(1411);
  auto e = e_in;
  BEN_TRACE_LINE(1412);
  if (e.uuid.empty()) {
    e.uuid = core_crypto__new_uuid();
  }
  BEN_TRACE_LINE(1414);
  if (e.group_uuid.empty()) {
    e.group_uuid = v.root_uuid;
  }
  BEN_TRACE_LINE(1416);
  e.group_name = core_vault__vault_group_name(v, e.group_uuid);
  BEN_TRACE_LINE(1417);
  auto now_s = ben::time_unix_secs();
  BEN_TRACE_LINE(1418);
  e.created_secs = now_s;
  BEN_TRACE_LINE(1419);
  e.modified_secs = now_s;
  BEN_TRACE_LINE(1420);
  e.location_changed_secs = ben::move(now_s);
  BEN_TRACE_LINE(1421);
  v.entries.push_back(e);
  BEN_TRACE_LINE(1422);
  v.dirty = true;
  BEN_TRACE_LINE(1423);
  return e;
}

ben::Result<Entry, AppError> core_vault__vault_update_entry(Vault& v, const Entry& updated) {
  BEN_TRACE_FN("core_vault__vault_update_entry", "src/core_vault.ben", 1425);
  BEN_TRACE_LINE(1426);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1427);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1428);
  while ((i < __ben_field_or_len(v.entries))) {
    if ((v.entries[i].uuid == updated.uuid)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1433);
  if ((idx < static_cast<int64_t>(0LL))) {
    return __ben_try_err(ben::String("Entry not found."));
  }
  BEN_TRACE_LINE(1435);
  auto old = v.entries[idx];
  BEN_TRACE_LINE(1436);
  auto e = updated;
  BEN_TRACE_LINE(1437);
  e.history = old.history;
  BEN_TRACE_LINE(1438);
  e.history.push_back(HistoryItem{core_vault___fmt_iso(old.modified_secs), old.modified_secs, old.title, old.username, old.password, old.url, old.notes, old.totp_uri, old.tags, old.custom_fields});
  BEN_TRACE_LINE(1450);
  if (e.group_uuid.empty()) {
    e.group_uuid = old.group_uuid;
  }
  BEN_TRACE_LINE(1452);
  e.group_name = core_vault__vault_group_name(v, e.group_uuid);
  BEN_TRACE_LINE(1453);
  e.modified_secs = ben::time_unix_secs();
  BEN_TRACE_LINE(1454);
  v.entries.set(idx, e);
  BEN_TRACE_LINE(1455);
  v.dirty = true;
  BEN_TRACE_LINE(1456);
  return e;
}

ben::Result<ben::Unit, AppError> core_vault__vault_delete_entry(Vault& v, const ben::String& uuid, bool permanent) {
  BEN_TRACE_FN("core_vault__vault_delete_entry", "src/core_vault.ben", 1458);
  BEN_TRACE_LINE(1459);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1460);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1461);
  while ((i < __ben_field_or_len(v.entries))) {
    if ((v.entries[i].uuid == uuid)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1466);
  if ((idx < static_cast<int64_t>(0LL))) {
    return __ben_try_err(ben::String("Entry not found."));
  }
  BEN_TRACE_LINE(1468);
  auto e = v.entries[idx];
  BEN_TRACE_LINE(1469);
  if ((((permanent || e.in_recycle_bin) || (!v.recyclebin_enabled)) || v.recyclebin_uuid.empty())) {
    ben::Array<Entry> next;
    int64_t j = static_cast<int64_t>(0LL);
    while ((j < __ben_field_or_len(v.entries))) {
      if ((j != idx)) {
        next.push_back(v.entries[j]);
      }
      j += static_cast<int64_t>(1LL);
    }
    v.entries = ben::move(next);
    v.deleted_objects.push_back(DeletedObject{e.uuid, ben::time_unix_secs()});
  } else {
    e.prev_parent_uuid = e.group_uuid;
    e.group_uuid = v.recyclebin_uuid;
    e.group_name = ben::String("Recycle Bin");
    e.in_recycle_bin = true;
    e.location_changed_secs = ben::time_unix_secs();
    v.entries.set(idx, ben::move(e));
  }
  BEN_TRACE_LINE(1485);
  v.dirty = true;
  BEN_TRACE_LINE(1486);
  return ben::Unit{};
}

ben::Result<ben::Unit, AppError> core_vault__vault_restore_entry(Vault& v, const ben::String& uuid) {
  BEN_TRACE_FN("core_vault__vault_restore_entry", "src/core_vault.ben", 1488);
  BEN_TRACE_LINE(1489);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1490);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1491);
  while ((i < __ben_field_or_len(v.entries))) {
    if ((v.entries[i].uuid == uuid)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1496);
  if ((idx < static_cast<int64_t>(0LL))) {
    return __ben_try_err(ben::String("Entry not found."));
  }
  BEN_TRACE_LINE(1498);
  auto e = v.entries[idx];
  BEN_TRACE_LINE(1499);
  auto target_g = e.prev_parent_uuid;
  BEN_TRACE_LINE(1500);
  if ((target_g.empty() || (target_g == v.recyclebin_uuid))) {
    target_g = v.root_uuid;
  }
  BEN_TRACE_LINE(1502);
  e.group_uuid = target_g;
  BEN_TRACE_LINE(1503);
  e.group_name = core_vault__vault_group_name(v, target_g);
  BEN_TRACE_LINE(1504);
  e.in_recycle_bin = false;
  BEN_TRACE_LINE(1505);
  e.prev_parent_uuid = ben::String("");
  BEN_TRACE_LINE(1506);
  e.location_changed_secs = ben::time_unix_secs();
  BEN_TRACE_LINE(1507);
  v.entries.set(idx, ben::move(e));
  BEN_TRACE_LINE(1508);
  v.dirty = true;
  BEN_TRACE_LINE(1509);
  return ben::Unit{};
}

ben::Result<Entry, AppError> core_vault__vault_restore_history(Vault& v, const ben::String& uuid, int64_t hist_idx) {
  BEN_TRACE_FN("core_vault__vault_restore_history", "src/core_vault.ben", 1511);
  BEN_TRACE_LINE(1512);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(1513);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1514);
  while ((i < __ben_field_or_len(v.entries))) {
    if ((v.entries[i].uuid == uuid)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1519);
  if ((idx < static_cast<int64_t>(0LL))) {
    return __ben_try_err(ben::String("Entry not found."));
  }
  BEN_TRACE_LINE(1521);
  auto e = v.entries[idx];
  BEN_TRACE_LINE(1522);
  if (((hist_idx < static_cast<int64_t>(0LL)) || (hist_idx >= __ben_field_or_len(e.history)))) {
    return __ben_try_err(ben::String("History snapshot not found."));
  }
  BEN_TRACE_LINE(1524);
  auto h = e.history[hist_idx];
  BEN_TRACE_LINE(1525);
  e.history.push_back(HistoryItem{core_vault___fmt_iso(e.modified_secs), e.modified_secs, e.title, e.username, e.password, e.url, e.notes, e.totp_uri, e.tags, e.custom_fields});
  BEN_TRACE_LINE(1537);
  e.title = h.title;
  BEN_TRACE_LINE(1538);
  e.username = h.username;
  BEN_TRACE_LINE(1539);
  e.password = h.password;
  BEN_TRACE_LINE(1540);
  e.url = h.url;
  BEN_TRACE_LINE(1541);
  e.notes = h.notes;
  BEN_TRACE_LINE(1542);
  e.totp_uri = h.totp_uri;
  BEN_TRACE_LINE(1543);
  e.tags = h.tags;
  BEN_TRACE_LINE(1544);
  e.custom_fields = h.custom_fields;
  BEN_TRACE_LINE(1545);
  e.modified_secs = ben::time_unix_secs();
  BEN_TRACE_LINE(1546);
  v.entries.set(idx, e);
  BEN_TRACE_LINE(1547);
  v.dirty = true;
  BEN_TRACE_LINE(1548);
  return e;
}

int64_t core_vault__vault_enable_autotype_everywhere(Vault& v) {
  BEN_TRACE_FN("core_vault__vault_enable_autotype_everywhere", "src/core_vault.ben", 1550);
  BEN_TRACE_LINE(1551);
  int64_t changed = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1552);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1553);
  while ((i < __ben_field_or_len(v.entries))) {
    auto e = v.entries[i];
    if (((!e.in_recycle_bin) && (!e.autotype_enabled))) {
      e.autotype_enabled = true;
      e.modified_secs = ben::time_unix_secs();
      v.entries.set(i, e);
      changed += static_cast<int64_t>(1LL);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1561);
  if ((changed > static_cast<int64_t>(0LL))) {
    v.dirty = true;
  }
  BEN_TRACE_LINE(1563);
  return changed;
}

MergeSummary core_vault__vault_merge(Vault& local, const Vault& remote) {
  BEN_TRACE_FN("core_vault__vault_merge", "src/core_vault.ben", 1566);
  BEN_TRACE_LINE(1567);
  int64_t added_e = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1568);
  int64_t updated_e = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1569);
  int64_t deleted_e = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1570);
  int64_t added_g = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1572);
  { auto __ben_iter = remote.groups;
  for (const auto& rg : __ben_iter) {
    auto found = false;
    { auto __ben_iter = local.groups;
    for (const auto& lg : __ben_iter) {
      if ((lg.uuid == rg.uuid)) {
        found = true;
        break;
      }
    } }
    if ((!found)) {
      local.groups.push_back(rg);
      added_g += static_cast<int64_t>(1LL);
    }
  } }
  BEN_TRACE_LINE(1582);
  { auto __ben_iter = remote.entries;
  for (const auto& re : __ben_iter) {
    int64_t found_idx = (-static_cast<int64_t>(1LL));
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < __ben_field_or_len(local.entries))) {
      if ((local.entries[i].uuid == re.uuid)) {
        found_idx = i;
        break;
      }
      i += static_cast<int64_t>(1LL);
    }
    if ((found_idx < static_cast<int64_t>(0LL))) {
      auto del_by_local = false;
      { auto __ben_iter = local.deleted_objects;
      for (const auto& d : __ben_iter) {
        if (((d.uuid == re.uuid) && (d.deletion_secs >= re.modified_secs))) {
          del_by_local = true;
          break;
        }
      } }
      if ((!del_by_local)) {
        local.entries.push_back(re);
        added_e += static_cast<int64_t>(1LL);
      }
    } else {
      auto le = local.entries[found_idx];
      if ((re.modified_secs > le.modified_secs)) {
        auto merged = re;
        merged.history = le.history;
        merged.history.push_back(HistoryItem{core_vault___fmt_iso(le.modified_secs), le.modified_secs, le.title, le.username, le.password, le.url, le.notes, le.totp_uri, le.tags, le.custom_fields});
        local.entries.set(found_idx, merged);
        updated_e += static_cast<int64_t>(1LL);
      }
    }
  } }
  BEN_TRACE_LINE(1619);
  { auto __ben_iter = remote.deleted_objects;
  for (const auto& rd : __ben_iter) {
    int64_t i = static_cast<int64_t>(0LL);
    ben::Array<Entry> keep;
    auto removed_one = false;
    while ((i < __ben_field_or_len(local.entries))) {
      auto le = local.entries[i];
      if (((le.uuid == rd.uuid) && (rd.deletion_secs > le.modified_secs))) {
        removed_one = true;
        deleted_e += static_cast<int64_t>(1LL);
      } else {
        keep.push_back(le);
      }
      i += static_cast<int64_t>(1LL);
    }
    if (removed_one) {
      local.entries = keep;
      local.deleted_objects.push_back(rd);
    }
  } }
  BEN_TRACE_LINE(1635);
  auto changed = ((((added_e + updated_e) + deleted_e) + added_g) > static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1636);
  if (changed) {
    local.dirty = true;
  }
  BEN_TRACE_LINE(1638);
  return MergeSummary{added_e, updated_e, deleted_e, added_g, ben::move(changed)};
}

