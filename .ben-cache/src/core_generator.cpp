#include "ben_common.hpp"

ben::String core_generator___lower() {
  BEN_TRACE_FN("core_generator___lower", "src/core_generator.ben", 36);
  BEN_TRACE_LINE(37);
  return ben::String("abcdefghijklmnopqrstuvwxyz");
}

ben::String core_generator___upper() {
  BEN_TRACE_FN("core_generator___upper", "src/core_generator.ben", 39);
  BEN_TRACE_LINE(40);
  return ben::String("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
}

ben::String core_generator___digits() {
  BEN_TRACE_FN("core_generator___digits", "src/core_generator.ben", 42);
  BEN_TRACE_LINE(43);
  return ben::String("0123456789");
}

ben::String core_generator___symbols() {
  BEN_TRACE_FN("core_generator___symbols", "src/core_generator.ben", 45);
  BEN_TRACE_LINE(46);
  return ben::String("!@#$%^&*()-_=+[]{}|;:,.<>?");
}

ben::String core_generator___safe_symbols() {
  BEN_TRACE_FN("core_generator___safe_symbols", "src/core_generator.ben", 48);
  BEN_TRACE_LINE(49);
  return ben::String("!@#$%^&*_-+=");
}

ben::String core_generator___lookalikes() {
  BEN_TRACE_FN("core_generator___lookalikes", "src/core_generator.ben", 51);
  BEN_TRACE_LINE(52);
  return ben::String("Il1O0oB8S5Z2");
}

ben::String core_generator___hex_lower() {
  BEN_TRACE_FN("core_generator___hex_lower", "src/core_generator.ben", 54);
  BEN_TRACE_LINE(55);
  return ben::String("0123456789abcdef");
}

ben::String core_generator___hex_upper() {
  BEN_TRACE_FN("core_generator___hex_upper", "src/core_generator.ben", 57);
  BEN_TRACE_LINE(58);
  return ben::String("0123456789ABCDEF");
}

ben::Array<ben::String> core_generator___words() {
  BEN_TRACE_FN("core_generator___words", "src/core_generator.ben", 60);
  BEN_TRACE_LINE(61);
  return ben::make_arr_or_tup(ben::String("acorn"), ben::String("alder"), ben::String("amber"), ben::String("anchor"), ben::String("anise"), ben::String("anvil"), ben::String("apple"), ben::String("apron"), ben::String("arbor"), ben::String("arrow"), ben::String("aspen"), ben::String("atlas"), ben::String("attic"), ben::String("autumn"), ben::String("badge"), ben::String("baker"), ben::String("banjo"), ben::String("barley"), ben::String("barrel"), ben::String("basin"), ben::String("basket"), ben::String("beacon"), ben::String("beaver"), ben::String("beech"), ben::String("belfry"), ben::String("berry"), ben::String("birch"), ben::String("bison"), ben::String("blade"), ben::String("blanket"), ben::String("blossom"), ben::String("bobcat"), ben::String("boulder"), ben::String("bramble"), ben::String("branch"), ben::String("breeze"), ben::String("bridge"), ben::String("brook"), ben::String("brush"), ben::String("buckle"), ben::String("cabin"), ben::String("cactus"), ben::String("cairn"), ben::String("camper"), ben::String("candle"), ben::String("canopy"), ben::String("canyon"), ben::String("caravan"), ben::String("cardinal"), ben::String("cedar"), ben::String("cellar"), ben::String("chalk"), ben::String("chapel"), ben::String("cherry"), ben::String("chestnut"), ben::String("chime"), ben::String("cider"), ben::String("cinder"), ben::String("citron"), ben::String("clover"), ben::String("cobble"), ben::String("coffer"), ben::String("compass"), ben::String("copper"), ben::String("coral"), ben::String("cotton"), ben::String("cougar"), ben::String("coyote"), ben::String("cradle"), ben::String("crane"), ben::String("creek"), ben::String("crest"), ben::String("cricket"), ben::String("crocus"), ben::String("crown"), ben::String("crystal"), ben::String("cypress"), ben::String("dagger"), ben::String("dahlia"), ben::String("daisy"), ben::String("dancer"), ben::String("dawn"), ben::String("delta"), ben::String("dewdrop"), ben::String("dolphin"), ben::String("dove"), ben::String("drifter"), ben::String("drizzle"), ben::String("druid"), ben::String("dune"), ben::String("eagle"), ben::String("ember"), ben::String("emerald"), ben::String("ermine"), ben::String("estuary"), ben::String("fable"), ben::String("falcon"), ben::String("fennel"), ben::String("fern"), ben::String("fiddle"), ben::String("field"), ben::String("finch"), ben::String("fjord"), ben::String("flannel"), ben::String("flint"), ben::String("flora"), ben::String("flute"), ben::String("forest"), ben::String("forge"), ben::String("fossil"), ben::String("fountain"), ben::String("foxglove"), ben::String("frost"), ben::String("gable"), ben::String("galaxy"), ben::String("garden"), ben::String("garnet"), ben::String("geyser"), ben::String("ginger"), ben::String("glacier"), ben::String("glade"), ben::String("glider"), ben::String("gopher"), ben::String("granite"), ben::String("gravel"), ben::String("griffin"), ben::String("grove"), ben::String("harbor"), ben::String("harvest"), ben::String("hawk"), ben::String("hazel"), ben::String("hearth"), ben::String("heather"), ben::String("hemlock"), ben::String("heron"), ben::String("hickory"), ben::String("hilltop"), ben::String("hollow"), ben::String("honey"), ben::String("horizon"), ben::String("husk"), ben::String("icicle"), ben::String("indigo"), ben::String("inlet"), ben::String("iris"), ben::String("island"), ben::String("ivory"), ben::String("ivy"), ben::String("jackal"), ben::String("jade"), ben::String("jaguar"), ben::String("jasper"), ben::String("juniper"), ben::String("kayak"), ben::String("kelp"), ben::String("kestrel"), ben::String("kettle"), ben::String("keyway"), ben::String("kiln"), ben::String("kindle"), ben::String("kinglet"), ben::String("knoll"), ben::String("lagoon"), ben::String("lantern"), ben::String("larch"), ben::String("lark"), ben::String("latch"), ben::String("laurel"), ben::String("lavender"), ben::String("ledge"), ben::String("lemon"), ben::String("lichen"), ben::String("lilac"), ben::String("linden"), ben::String("linnet"), ben::String("lizard"), ben::String("locket"), ben::String("locust"), ben::String("lofty"), ben::String("loom"), ben::String("lotus"), ben::String("lumber"), ben::String("lupine"), ben::String("lynx"), ben::String("magpie"), ben::String("mahogany"), ben::String("mallard"), ben::String("mango"), ben::String("mantle"), ben::String("maple"), ben::String("marble"), ben::String("marigold"), ben::String("marmot"), ben::String("marsh"), ben::String("marten"), ben::String("meadow"), ben::String("melon"), ben::String("mercury"), ben::String("mesa"), ben::String("miller"), ben::String("minnow"), ben::String("mistle"), ben::String("monarch"), ben::String("moonbeam"), ben::String("moor"), ben::String("morning"), ben::String("moss"), ben::String("moth"), ben::String("mulberry"), ben::String("mustard"), ben::String("myrtle"), ben::String("narwhal"), ben::String("nectar"), ben::String("needle"), ben::String("nettle"), ben::String("newt"), ben::String("nimbus"), ben::String("nutmeg"), ben::String("oaken"), ben::String("oasis"), ben::String("oatmeal"), ben::String("obsidian"), ben::String("ocelot"), ben::String("ochre"), ben::String("olive"), ben::String("onyx"), ben::String("opal"), ben::String("orange"), ben::String("orchard"), ben::String("orchid"), ben::String("oriole"), ben::String("osprey"), ben::String("otter"), ben::String("owl"), ben::String("oyster"), ben::String("paddle"), ben::String("palace"), ben::String("panther"), ben::String("papaya"), ben::String("parchment"), ben::String("parsley"), ben::String("pasture"), ben::String("pebble"), ben::String("pelican"), ben::String("pepper"), ben::String("perch"), ben::String("petal"), ben::String("pewter"));
}

int64_t core_generator___rand_index(int64_t n) {
  BEN_TRACE_FN("core_generator___rand_index", "src/core_generator.ben", 95);
  BEN_TRACE_LINE(96);
  if ((n <= static_cast<int64_t>(1LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(98);
  auto r = core_crypto__random_u64();
  BEN_TRACE_LINE(99);
  return (r % n);
}

ben::String core_generator___pick_char(const ben::String& s) {
  BEN_TRACE_FN("core_generator___pick_char", "src/core_generator.ben", 101);
  BEN_TRACE_LINE(102);
  if (s.empty()) {
    return ben::String("");
  }
  BEN_TRACE_LINE(104);
  auto idx = core_generator___rand_index(__ben_field_or_len(s));
  BEN_TRACE_LINE(105);
  return ben::str_from_byte(ben::str_byte_at(s, idx));
}

bool core_generator___str_has_byte(const ben::String& s, int64_t b) {
  BEN_TRACE_FN("core_generator___str_has_byte", "src/core_generator.ben", 107);
  BEN_TRACE_LINE(108);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(109);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(110);
  while ((i < n)) {
    if ((ben::str_byte_at(s, i) == b)) {
      return true;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(114);
  return false;
}

ben::String core_generator___filter_chars(const ben::String& src, bool excl_lookalikes, const ben::String& excl_chars) {
  BEN_TRACE_FN("core_generator___filter_chars", "src/core_generator.ben", 116);
  BEN_TRACE_LINE(117);
  auto lk = core_generator___lookalikes();
  BEN_TRACE_LINE(118);
  auto out = ben::String("");
  BEN_TRACE_LINE(119);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(120);
  auto n = __ben_field_or_len(src);
  BEN_TRACE_LINE(121);
  while ((i < n)) {
    auto b = ben::str_byte_at(src, i);
    auto keep = true;
    if ((excl_lookalikes && core_generator___str_has_byte(lk, b))) {
      keep = false;
    }
    if ((keep && core_generator___str_has_byte(excl_chars, b))) {
      keep = false;
    }
    if (keep) {
      out += ben::str_from_byte(b);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(131);
  return out;
}

ben::Array<ben::String> core_generator___shuffle_chars(const ben::Array<ben::String>& arr) {
  BEN_TRACE_FN("core_generator___shuffle_chars", "src/core_generator.ben", 133);
  BEN_TRACE_LINE(134);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(135);
  { auto __ben_iter = arr;
  for (const auto& x : __ben_iter) {
    out.push_back(x);
  } }
  BEN_TRACE_LINE(137);
  auto i = (__ben_field_or_len(out) - static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(138);
  while ((i > static_cast<int64_t>(0LL))) {
    auto j = core_generator___rand_index((i + static_cast<int64_t>(1LL)));
    auto tmp = out[i];
    out.set(i, out[j]);
    out.set(j, tmp);
    i -= static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(144);
  return out;
}

ben::String core_generator___capitalize_word(const ben::String& w) {
  BEN_TRACE_FN("core_generator___capitalize_word", "src/core_generator.ben", 146);
  BEN_TRACE_LINE(147);
  if (w.empty()) {
    return w;
  }
  BEN_TRACE_LINE(149);
  auto first = ben::str_from_byte(ben::str_byte_at(w, static_cast<int64_t>(0LL))).to_upper();
  BEN_TRACE_LINE(150);
  if ((__ben_field_or_len(w) == static_cast<int64_t>(1LL))) {
    return first;
  }
  BEN_TRACE_LINE(152);
  return (ben::to_str(first) + ben::to_str(ben::ben_slice(w, static_cast<int64_t>(1LL), static_cast<int64_t>(w.size()))));
}

ben::String core_generator__generate_password(const PasswordOptions& opts) {
  BEN_TRACE_FN("core_generator__generate_password", "src/core_generator.ben", 154);
  BEN_TRACE_LINE(155);
  auto length = opts.pw_len;
  BEN_TRACE_LINE(156);
  if ((length < static_cast<int64_t>(4LL))) {
    length = static_cast<int64_t>(4LL);
  }
  BEN_TRACE_LINE(158);
  if ((length > static_cast<int64_t>(256LL))) {
    length = static_cast<int64_t>(256LL);
  }
  BEN_TRACE_LINE(160);
  auto sym_src = core_generator___symbols();
  BEN_TRACE_LINE(161);
  if ((!opts.custom_symbols.empty())) {
    sym_src = opts.custom_symbols;
  }
  BEN_TRACE_LINE(164);
  ben::Array<ben::String> groups;
  BEN_TRACE_LINE(165);
  if (opts.lowercase) {
    auto g = core_generator___filter_chars(core_generator___lower(), opts.exclude_lookalikes, opts.exclude_chars);
    if ((!g.empty())) {
      groups.push_back(g);
    }
  }
  BEN_TRACE_LINE(169);
  if (opts.uppercase) {
    auto g = core_generator___filter_chars(core_generator___upper(), opts.exclude_lookalikes, opts.exclude_chars);
    if ((!g.empty())) {
      groups.push_back(g);
    }
  }
  BEN_TRACE_LINE(173);
  if (opts.digits) {
    auto g = core_generator___filter_chars(core_generator___digits(), opts.exclude_lookalikes, opts.exclude_chars);
    if ((!g.empty())) {
      groups.push_back(g);
    }
  }
  BEN_TRACE_LINE(177);
  if (opts.symbols) {
    auto g = core_generator___filter_chars(sym_src, opts.exclude_lookalikes, opts.exclude_chars);
    if ((!g.empty())) {
      groups.push_back(g);
    }
  }
  BEN_TRACE_LINE(181);
  if (groups.empty()) {
    groups.push_back(core_generator___filter_chars(core_generator___lower(), opts.exclude_lookalikes, ben::String("")));
    groups.push_back(core_generator___filter_chars(core_generator___digits(), opts.exclude_lookalikes, ben::String("")));
  }
  BEN_TRACE_LINE(185);
  auto pool = ben::String("");
  BEN_TRACE_LINE(186);
  { auto __ben_iter = groups;
  for (const auto& g : __ben_iter) {
    pool += g;
  } }
  BEN_TRACE_LINE(189);
  ben::Array<ben::String> chars;
  BEN_TRACE_LINE(190);
  if (opts.ensure_every_group) {
    { auto __ben_iter = groups;
    for (const auto& g : __ben_iter) {
      if (((__ben_field_or_len(chars) < length) && (!g.empty()))) {
        chars.push_back(core_generator___pick_char(g));
      }
    } }
  }
  BEN_TRACE_LINE(194);
  while ((__ben_field_or_len(chars) < length)) {
    chars.push_back(core_generator___pick_char(pool));
  }
  BEN_TRACE_LINE(196);
  auto shuffled = core_generator___shuffle_chars(chars);
  BEN_TRACE_LINE(197);
  return ben::str_join(shuffled, ben::String(""));
}

ben::String core_generator__generate_passphrase(const PassphraseOptions& opts) {
  BEN_TRACE_FN("core_generator__generate_passphrase", "src/core_generator.ben", 199);
  BEN_TRACE_LINE(200);
  auto words = core_generator___words();
  BEN_TRACE_LINE(201);
  auto count = opts.words;
  BEN_TRACE_LINE(202);
  if ((count < static_cast<int64_t>(3LL))) {
    count = static_cast<int64_t>(3LL);
  }
  BEN_TRACE_LINE(204);
  if ((count > static_cast<int64_t>(16LL))) {
    count = static_cast<int64_t>(16LL);
  }
  BEN_TRACE_LINE(206);
  auto sep = opts.separator;
  BEN_TRACE_LINE(207);
  if (sep.empty()) {
    sep = ben::String("-");
  }
  BEN_TRACE_LINE(210);
  auto wc = opts.word_case.trim().to_lower();
  BEN_TRACE_LINE(211);
  if (wc.empty()) {
    if (opts.capitalize) {
      wc = ben::String("title");
    } else {
      wc = ben::String("lower");
    }
  }
  BEN_TRACE_LINE(217);
  ben::Array<ben::String> chosen;
  BEN_TRACE_LINE(218);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(219);
  while ((i < count)) {
    auto w = words[core_generator___rand_index(__ben_field_or_len(words))];
    if ((wc == ben::String("upper"))) {
      chosen.push_back(w.to_upper());
    } else {
      if ((wc == ben::String("lower"))) {
        chosen.push_back(w);
      } else {
        if ((wc == ben::String("random"))) {
          if ((core_generator___rand_index(static_cast<int64_t>(2LL)) == static_cast<int64_t>(0LL))) {
            chosen.push_back(core_generator___capitalize_word(w));
          } else {
            chosen.push_back(w);
          }
        } else {
          chosen.push_back(core_generator___capitalize_word(w));
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(234);
  if ((opts.include_number && (__ben_field_or_len(chosen) > static_cast<int64_t>(0LL)))) {
    auto idx = core_generator___rand_index(__ben_field_or_len(chosen));
    auto d = core_generator___rand_index(static_cast<int64_t>(10LL));
    chosen.set(idx, (ben::to_str(chosen[idx]) + ben::to_str(d)));
  }
  BEN_TRACE_LINE(238);
  if ((opts.include_symbol && (__ben_field_or_len(chosen) > static_cast<int64_t>(0LL)))) {
    auto idx = core_generator___rand_index(__ben_field_or_len(chosen));
    auto s = core_generator___pick_char(core_generator___safe_symbols());
    chosen.set(idx, (ben::to_str(chosen[idx]) + ben::to_str(s)));
  }
  BEN_TRACE_LINE(243);
  return ben::str_join(chosen, sep);
}

ben::String core_generator__generate_pronounceable(const PronounceableOptions& opts) {
  BEN_TRACE_FN("core_generator__generate_pronounceable", "src/core_generator.ben", 245);
  BEN_TRACE_LINE(246);
  auto cons = ben::String("bcdfghjkmnpqrstvwxz");
  BEN_TRACE_LINE(247);
  auto vow = ben::String("aeiou");
  BEN_TRACE_LINE(248);
  auto groups = opts.groups;
  BEN_TRACE_LINE(249);
  if ((groups < static_cast<int64_t>(2LL))) {
    groups = static_cast<int64_t>(2LL);
  }
  BEN_TRACE_LINE(251);
  if ((groups > static_cast<int64_t>(8LL))) {
    groups = static_cast<int64_t>(8LL);
  }
  BEN_TRACE_LINE(253);
  auto glen = opts.group_length;
  BEN_TRACE_LINE(254);
  if ((glen < static_cast<int64_t>(4LL))) {
    glen = static_cast<int64_t>(4LL);
  }
  BEN_TRACE_LINE(256);
  if ((glen > static_cast<int64_t>(12LL))) {
    glen = static_cast<int64_t>(12LL);
  }
  BEN_TRACE_LINE(258);
  auto sep = opts.separator;
  BEN_TRACE_LINE(259);
  if (sep.empty()) {
    sep = ben::String("-");
  }
  BEN_TRACE_LINE(262);
  int64_t cap_idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(263);
  if (opts.capitalize) {
    cap_idx = core_generator___rand_index(groups);
  }
  BEN_TRACE_LINE(265);
  int64_t dig_idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(266);
  if (opts.include_digit) {
    dig_idx = core_generator___rand_index(groups);
  }
  BEN_TRACE_LINE(269);
  ben::Array<ben::String> parts;
  BEN_TRACE_LINE(270);
  int64_t gi = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(271);
  while ((gi < groups)) {
    auto g = ben::String("");
    int64_t ci = static_cast<int64_t>(0LL);
    while ((ci < glen)) {
      if (((ci == static_cast<int64_t>(0LL)) && (gi == dig_idx))) {
        g += core_generator___pick_char(ben::String("23456789"));
      } else {
        if (((ci % static_cast<int64_t>(2LL)) == static_cast<int64_t>(0LL))) {
          auto ch = core_generator___pick_char(cons);
          if (((ci == static_cast<int64_t>(0LL)) && (gi == cap_idx))) {
            ch = ch.to_upper();
          }
          g += ch;
        } else {
          g += core_generator___pick_char(vow);
        }
      }
      ci += static_cast<int64_t>(1LL);
    }
    parts.push_back(g);
    gi += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(287);
  return ben::str_join(parts, sep);
}

ben::String core_generator__generate_pin(int64_t length) {
  BEN_TRACE_FN("core_generator__generate_pin", "src/core_generator.ben", 289);
  BEN_TRACE_LINE(290);
  auto len_v = length;
  BEN_TRACE_LINE(291);
  if ((len_v < static_cast<int64_t>(4LL))) {
    len_v = static_cast<int64_t>(4LL);
  }
  BEN_TRACE_LINE(293);
  if ((len_v > static_cast<int64_t>(16LL))) {
    len_v = static_cast<int64_t>(16LL);
  }
  BEN_TRACE_LINE(295);
  auto out = ben::String("");
  BEN_TRACE_LINE(296);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(297);
  while ((i < len_v)) {
    out += core_generator___pick_char(core_generator___digits());
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(300);
  return out;
}

ben::String core_generator__generate_hex(int64_t length, bool uppercase) {
  BEN_TRACE_FN("core_generator__generate_hex", "src/core_generator.ben", 302);
  BEN_TRACE_LINE(303);
  auto len_v = length;
  BEN_TRACE_LINE(304);
  if ((len_v < static_cast<int64_t>(8LL))) {
    len_v = static_cast<int64_t>(8LL);
  }
  BEN_TRACE_LINE(306);
  if ((len_v > static_cast<int64_t>(256LL))) {
    len_v = static_cast<int64_t>(256LL);
  }
  BEN_TRACE_LINE(308);
  auto alpha = core_generator___hex_lower();
  BEN_TRACE_LINE(309);
  if (uppercase) {
    alpha = core_generator___hex_upper();
  }
  BEN_TRACE_LINE(311);
  auto out = ben::String("");
  BEN_TRACE_LINE(312);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(313);
  while ((i < len_v)) {
    out += core_generator___pick_char(alpha);
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(316);
  return out;
}

ben::String core_generator__generate_pattern(const ben::String& pattern) {
  BEN_TRACE_FN("core_generator__generate_pattern", "src/core_generator.ben", 318);
  BEN_TRACE_LINE(319);
  auto cons = ben::String("bcdfghjkmnpqrstvwxz");
  BEN_TRACE_LINE(320);
  auto vow = ben::String("aeiou");
  BEN_TRACE_LINE(321);
  auto letters = (ben::to_str(core_generator___lower()) + ben::to_str(core_generator___upper()));
  BEN_TRACE_LINE(322);
  auto all_chars = (ben::to_str(letters) + ben::to_str(core_generator___digits()) + ben::to_str(core_generator___safe_symbols()));
  BEN_TRACE_LINE(323);
  auto words = core_generator___words();
  BEN_TRACE_LINE(324);
  auto out = ben::String("");
  BEN_TRACE_LINE(325);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(326);
  auto n = __ben_field_or_len(pattern);
  BEN_TRACE_LINE(327);
  while ((i < n)) {
    auto c = ben::str_byte_at(pattern, i);
    if (((c == static_cast<int64_t>(92LL)) && ((i + static_cast<int64_t>(1LL)) < n))) {
      out += ben::str_from_byte(ben::str_byte_at(pattern, (i + static_cast<int64_t>(1LL))));
      i += static_cast<int64_t>(2LL);
      continue;
    }
    if ((c == static_cast<int64_t>(97LL))) {
      out += core_generator___pick_char(core_generator___lower());
    } else {
      if ((c == static_cast<int64_t>(65LL))) {
        out += core_generator___pick_char(core_generator___upper());
      } else {
        if ((c == static_cast<int64_t>(108LL))) {
          out += core_generator___pick_char(letters);
        } else {
          if ((c == static_cast<int64_t>(100LL))) {
            out += core_generator___pick_char(core_generator___digits());
          } else {
            if ((c == static_cast<int64_t>(115LL))) {
              out += core_generator___pick_char(core_generator___safe_symbols());
            } else {
              if ((c == static_cast<int64_t>(83LL))) {
                out += core_generator___pick_char(core_generator___symbols());
              } else {
                if ((c == static_cast<int64_t>(104LL))) {
                  out += core_generator___pick_char(core_generator___hex_lower());
                } else {
                  if ((c == static_cast<int64_t>(72LL))) {
                    out += core_generator___pick_char(core_generator___hex_upper());
                  } else {
                    if ((c == static_cast<int64_t>(99LL))) {
                      out += core_generator___pick_char(cons);
                    } else {
                      if ((c == static_cast<int64_t>(118LL))) {
                        out += core_generator___pick_char(vow);
                      } else {
                        if ((c == static_cast<int64_t>(119LL))) {
                          out += words[core_generator___rand_index(__ben_field_or_len(words))];
                        } else {
                          if ((c == static_cast<int64_t>(87LL))) {
                            out += core_generator___capitalize_word(words[core_generator___rand_index(__ben_field_or_len(words))]);
                          } else {
                            if ((c == static_cast<int64_t>(42LL))) {
                              out += core_generator___pick_char(all_chars);
                            } else {
                              out += ben::str_from_byte(c);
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
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(362);
  return out;
}

int64_t core_generator___log2_x1000(int64_t pool) {
  BEN_TRACE_FN("core_generator___log2_x1000", "src/core_generator.ben", 364);
  BEN_TRACE_LINE(365);
  if ((pool <= static_cast<int64_t>(10LL))) {
    return static_cast<int64_t>(3322LL);
  }
  BEN_TRACE_LINE(367);
  if ((pool <= static_cast<int64_t>(26LL))) {
    return static_cast<int64_t>(4700LL);
  }
  BEN_TRACE_LINE(369);
  if ((pool <= static_cast<int64_t>(32LL))) {
    return static_cast<int64_t>(5000LL);
  }
  BEN_TRACE_LINE(371);
  if ((pool <= static_cast<int64_t>(36LL))) {
    return static_cast<int64_t>(5170LL);
  }
  BEN_TRACE_LINE(373);
  if ((pool <= static_cast<int64_t>(52LL))) {
    return static_cast<int64_t>(5700LL);
  }
  BEN_TRACE_LINE(375);
  if ((pool <= static_cast<int64_t>(62LL))) {
    return static_cast<int64_t>(5954LL);
  }
  BEN_TRACE_LINE(377);
  if ((pool <= static_cast<int64_t>(68LL))) {
    return static_cast<int64_t>(6087LL);
  }
  BEN_TRACE_LINE(379);
  if ((pool <= static_cast<int64_t>(84LL))) {
    return static_cast<int64_t>(6392LL);
  }
  BEN_TRACE_LINE(381);
  return static_cast<int64_t>(6555LL);
}

StrengthInfo core_generator__evaluate_strength(const ben::String& pw) {
  BEN_TRACE_FN("core_generator__evaluate_strength", "src/core_generator.ben", 383);
  BEN_TRACE_LINE(384);
  if (pw.empty()) {
    return StrengthInfo{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String("Empty")};
  }
  BEN_TRACE_LINE(386);
  auto has_low = false;
  BEN_TRACE_LINE(387);
  auto has_up = false;
  BEN_TRACE_LINE(388);
  auto has_dig = false;
  BEN_TRACE_LINE(389);
  auto has_sym = false;
  BEN_TRACE_LINE(390);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(391);
  auto n = __ben_field_or_len(pw);
  BEN_TRACE_LINE(392);
  while ((i < n)) {
    auto c = ben::str_byte_at(pw, i);
    if (((c >= static_cast<int64_t>(97LL)) && (c <= static_cast<int64_t>(122LL)))) {
      has_low = true;
    } else {
      if (((c >= static_cast<int64_t>(65LL)) && (c <= static_cast<int64_t>(90LL)))) {
        has_up = true;
      } else {
        if (((c >= static_cast<int64_t>(48LL)) && (c <= static_cast<int64_t>(57LL)))) {
          has_dig = true;
        } else {
          has_sym = true;
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(403);
  int64_t pool = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(404);
  if (has_low) {
    pool += static_cast<int64_t>(26LL);
  }
  BEN_TRACE_LINE(406);
  if (has_up) {
    pool += static_cast<int64_t>(26LL);
  }
  BEN_TRACE_LINE(408);
  if (has_dig) {
    pool += static_cast<int64_t>(10LL);
  }
  BEN_TRACE_LINE(410);
  if (has_sym) {
    pool += static_cast<int64_t>(32LL);
  }
  BEN_TRACE_LINE(412);
  if ((pool < static_cast<int64_t>(10LL))) {
    pool = static_cast<int64_t>(10LL);
  }
  BEN_TRACE_LINE(414);
  auto bits = ((n * core_generator___log2_x1000(pool)) / static_cast<int64_t>(1000LL));
  BEN_TRACE_LINE(415);
  int64_t score = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(416);
  auto label = ben::String("Weak");
  BEN_TRACE_LINE(417);
  if ((bits >= static_cast<int64_t>(100LL))) {
    score = static_cast<int64_t>(4LL);
    label = ben::String("Excellent");
  } else {
    if ((bits >= static_cast<int64_t>(75LL))) {
      score = static_cast<int64_t>(3LL);
      label = ben::String("Strong");
    } else {
      if ((bits >= static_cast<int64_t>(55LL))) {
        score = static_cast<int64_t>(2LL);
        label = ben::String("Good");
      } else {
        if ((bits >= static_cast<int64_t>(35LL))) {
          score = static_cast<int64_t>(1LL);
          label = ben::String("Fair");
        }
      }
    }
  }
  BEN_TRACE_LINE(429);
  return StrengthInfo{ben::move(bits), score, ben::move(label)};
}

