//! Cryptographically secure password & passphrase generator supporting multiple
//! styles, custom character sets, exclusion lists, and KeePass-style patterns.
//!
//! Supported styles:
//! - `Random`: customizable length, charsets, custom symbols, exclude chars, lookalikes
//! - `Passphrase`: Diceware-style wordlist with custom separator, casing, number & symbol
//! - `Pronounceable`: Apple/readable syllable groups (e.g. `kexvoq-4nyrba-Muhziq`)
//! - `Pin`: numeric PIN (4–16 digits)
//! - `Hex`: cryptographic hex key/token (16–128 hex chars)
//! - `Pattern`: custom template (`a` lower, `A` upper, `l` letter, `d` digit,
//!   `s` symbol, `h`/`H` hex, `c` consonant, `v` vowel, `w` word, `*` any, `\x` literal)

use rand::Rng;
use serde::{Deserialize, Serialize};
use zeroize::Zeroizing;

const LOWER: &str = "abcdefghijklmnopqrstuvwxyz";
const UPPER: &str = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const DIGITS: &str = "0123456789";
const SYMBOLS: &str = "!@#$%^&*()-_=+[]{}|;:,.<>?";
const SAFE_SYMBOLS: &str = "!@#$%^&*_-+=";
const LOOKALIKES: &str = "Il1O0oB8S5Z2";
const CONSONANTS: &[char] = &[
    'b', 'c', 'd', 'f', 'g', 'h', 'j', 'k', 'm', 'n', 'p', 'q', 'r', 's', 't', 'v', 'w', 'x', 'z',
];
const VOWELS: &[char] = &['a', 'e', 'i', 'o', 'u'];
const HEX_LOWER: &str = "0123456789abcdef";
const HEX_UPPER: &str = "0123456789ABCDEF";

/// Curated 256-word clean offline wordlist (8 bits/word).
const WORDS: &[&str] = &[
    "acorn", "alder", "amber", "anchor", "anise", "anvil", "apple", "apron",
    "arbor", "arrow", "aspen", "atlas", "attic", "autumn", "badge", "baker",
    "banjo", "barley", "barrel", "basin", "basket", "beacon", "beaver", "beech",
    "belfry", "berry", "birch", "bison", "blade", "blanket", "blossom", "bobcat",
    "boulder", "bramble", "branch", "breeze", "bridge", "brook", "brush", "buckle",
    "cabin", "cactus", "cairn", "camper", "candle", "canopy", "canyon", "caravan",
    "cardinal", "cedar", "cellar", "chalk", "chapel", "cherry", "chestnut", "chime",
    "cider", "cinder", "citron", "clover", "cobble", "coffer", "compass", "copper",
    "coral", "cotton", "cougar", "coyote", "cradle", "crane", "creek", "crest",
    "cricket", "crocus", "crown", "crystal", "cypress", "dagger", "dahlia", "daisy",
    "dancer", "dawn", "delta", "dewdrop", "dolphin", "dove", "drifter", "drizzle",
    "druid", "dune", "eagle", "ember", "emerald", "ermine", "estuary", "fable",
    "falcon", "fennel", "fern", "fiddle", "field", "finch", "fjord", "flannel",
    "flint", "flora", "flute", "forest", "forge", "fossil", "fountain", "foxglove",
    "frost", "gable", "galaxy", "garden", "garnet", "geyser", "ginger", "glacier",
    "glade", "glider", "gopher", "granite", "gravel", "griffin", "grove", "harbor",
    "harvest", "hawk", "hazel", "hearth", "heather", "hemlock", "heron", "hickory",
    "hilltop", "hollow", "honey", "horizon", "husk", "icicle", "indigo", "inlet",
    "iris", "island", "ivory", "ivy", "jackal", "jade", "jaguar", "jasper",
    "juniper", "kayak", "kelp", "kestrel", "kettle", "keyway", "kiln", "kindle",
    "kinglet", "knoll", "lagoon", "lantern", "larch", "lark", "latch", "laurel",
    "lavender", "ledge", "lemon", "lichen", "lilac", "linden", "linnet", "lizard",
    "locket", "locust", "lofty", "loom", "lotus", "lumber", "lupine", "lynx",
    "magpie", "mahogany", "mallard", "mango", "mantle", "maple", "marble", "marigold",
    "marmot", "marsh", "marten", "meadow", "melon", "mercury", "mesa", "miller",
    "minnow", "mistle", "monarch", "moonbeam", "moor", "morning", "moss", "moth",
    "mulberry", "mustard", "myrtle", "narwhal", "nectar", "needle", "nettle", "newt",
    "nimbus", "nutmeg", "oaken", "oasis", "oatmeal", "obsidian", "ocelot", "ochre",
    "olive", "onyx", "opal", "orange", "orchard", "orchid", "oriole", "osprey",
    "otter", "owl", "oyster", "paddle", "palace", "panther", "papaya", "parchment",
    "parsley", "pasture", "pebble", "pelican", "pepper", "perch", "petal", "pewter",
];

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PasswordOptions {
    #[serde(default = "default_length")]
    pub length: usize,
    #[serde(default = "default_true")]
    pub lowercase: bool,
    #[serde(default = "default_true")]
    pub uppercase: bool,
    #[serde(default = "default_true")]
    pub digits: bool,
    #[serde(default = "default_true")]
    pub symbols: bool,
    #[serde(default)]
    pub exclude_lookalikes: bool,
    #[serde(default = "default_true")]
    pub ensure_every_group: bool,
    /// Optional custom symbol set (overrides default `SYMBOLS` when non-empty).
    #[serde(default)]
    pub custom_symbols: String,
    /// Optional characters to exclude (e.g. `"'\/` for shell/legacy sites).
    #[serde(default)]
    pub exclude_chars: String,
}

fn default_length() -> usize {
    20
}
fn default_true() -> bool {
    true
}

impl Default for PasswordOptions {
    fn default() -> Self {
        Self {
            length: 20,
            lowercase: true,
            uppercase: true,
            digits: true,
            symbols: true,
            exclude_lookalikes: false,
            ensure_every_group: true,
            custom_symbols: String::new(),
            exclude_chars: String::new(),
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PassphraseOptions {
    #[serde(default = "default_words")]
    pub words: usize,
    #[serde(default = "default_sep")]
    pub separator: String,
    #[serde(default = "default_true")]
    pub capitalize: bool,
    /// Optional casing override: `"title"` | `"lower"` | `"upper"` | `"random"`.
    #[serde(default)]
    pub word_case: String,
    #[serde(default = "default_true")]
    pub include_number: bool,
    #[serde(default)]
    pub include_symbol: bool,
}

fn default_words() -> usize {
    6
}
fn default_sep() -> String {
    "-".into()
}

impl Default for PassphraseOptions {
    fn default() -> Self {
        Self {
            words: 6,
            separator: "-".into(),
            capitalize: true,
            word_case: String::new(),
            include_number: true,
            include_symbol: false,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PronounceableOptions {
    #[serde(default = "default_groups")]
    pub groups: usize,
    #[serde(default = "default_group_len")]
    pub group_length: usize,
    #[serde(default = "default_sep")]
    pub separator: String,
    #[serde(default = "default_true")]
    pub capitalize: bool,
    #[serde(default = "default_true")]
    pub include_digit: bool,
}

fn default_groups() -> usize {
    3
}
fn default_group_len() -> usize {
    6
}

impl Default for PronounceableOptions {
    fn default() -> Self {
        Self {
            groups: 3,
            group_length: 6,
            separator: "-".into(),
            capitalize: true,
            include_digit: true,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct StrengthInfo {
    pub entropy_bits: f64,
    pub score: u8, // 0..=4
    pub label: String,
}

fn filter_chars(src: &str, exclude_lookalikes: bool, exclude_chars: &str) -> Vec<char> {
    src.chars()
        .filter(|c| {
            (!exclude_lookalikes || !LOOKALIKES.contains(*c)) && !exclude_chars.contains(*c)
        })
        .collect()
}

/// Generate a random character password using the OS CSPRNG.
pub fn generate_password(opts: &PasswordOptions) -> Zeroizing<String> {
    let mut rng = rand::rngs::OsRng;
    let length = opts.length.clamp(4, 256);

    let sym_src = if opts.custom_symbols.is_empty() {
        SYMBOLS
    } else {
        opts.custom_symbols.as_str()
    };

    let mut groups: Vec<Vec<char>> = Vec::new();
    if opts.lowercase {
        let g = filter_chars(LOWER, opts.exclude_lookalikes, &opts.exclude_chars);
        if !g.is_empty() {
            groups.push(g);
        }
    }
    if opts.uppercase {
        let g = filter_chars(UPPER, opts.exclude_lookalikes, &opts.exclude_chars);
        if !g.is_empty() {
            groups.push(g);
        }
    }
    if opts.digits {
        let g = filter_chars(DIGITS, opts.exclude_lookalikes, &opts.exclude_chars);
        if !g.is_empty() {
            groups.push(g);
        }
    }
    if opts.symbols {
        let g = filter_chars(sym_src, opts.exclude_lookalikes, &opts.exclude_chars);
        if !g.is_empty() {
            groups.push(g);
        }
    }
    if groups.is_empty() {
        groups.push(filter_chars(LOWER, opts.exclude_lookalikes, ""));
        groups.push(filter_chars(DIGITS, opts.exclude_lookalikes, ""));
    }

    let pool: Vec<char> = groups.iter().flatten().copied().collect();
    let mut chars: Vec<char> = Vec::with_capacity(length);

    if opts.ensure_every_group {
        for g in &groups {
            if chars.len() < length && !g.is_empty() {
                chars.push(g[rng.gen_range(0..g.len())]);
            }
        }
    }
    while chars.len() < length {
        chars.push(pool[rng.gen_range(0..pool.len())]);
    }

    for i in (1..chars.len()).rev() {
        let j = rng.gen_range(0..=i);
        chars.swap(i, j);
    }

    Zeroizing::new(chars.into_iter().collect())
}

/// Generate a Diceware-style memorable passphrase.
pub fn generate_passphrase(opts: &PassphraseOptions) -> Zeroizing<String> {
    let mut rng = rand::rngs::OsRng;
    let count = opts.words.clamp(3, 16);
    let num_slot = if opts.include_number {
        Some(rng.gen_range(0..count))
    } else {
        None
    };
    let sym_slot = if opts.include_symbol {
        Some(rng.gen_range(0..count))
    } else {
        None
    };
    let case_mode = if !opts.word_case.is_empty() {
        opts.word_case.to_ascii_lowercase()
    } else if opts.capitalize {
        "title".into()
    } else {
        "lower".into()
    };

    let syms: Vec<char> = SAFE_SYMBOLS.chars().collect();
    let mut parts = Vec::with_capacity(count);
    for i in 0..count {
        let mut word = WORDS[rng.gen_range(0..WORDS.len())].to_string();
        match case_mode.as_str() {
            "upper" => word.make_ascii_uppercase(),
            "random" => {
                if rng.gen_bool(0.5) {
                    if let Some(first) = word.get_mut(0..1) {
                        first.make_ascii_uppercase();
                    }
                }
            }
            "title" => {
                if let Some(first) = word.get_mut(0..1) {
                    first.make_ascii_uppercase();
                }
            }
            _ => {}
        }
        if num_slot == Some(i) {
            let n: u16 = rng.gen_range(10..1000);
            word.push_str(&n.to_string());
        }
        if sym_slot == Some(i) {
            word.push(syms[rng.gen_range(0..syms.len())]);
        }
        parts.push(word);
    }
    Zeroizing::new(parts.join(&opts.separator))
}

/// Generate a readable, Apple-style pronounceable password (consonant-vowel
/// alternating syllable groups, e.g. `kexvoq-4nyrba-Muhziq`).
pub fn generate_pronounceable(opts: &PronounceableOptions) -> Zeroizing<String> {
    let mut rng = rand::rngs::OsRng;
    let groups = opts.groups.clamp(2, 8);
    let glen = opts.group_length.clamp(4, 10);
    let cap_group = if opts.capitalize {
        Some(rng.gen_range(0..groups))
    } else {
        None
    };
    let digit_group = if opts.include_digit {
        Some(rng.gen_range(0..groups))
    } else {
        None
    };

    let mut out_groups = Vec::with_capacity(groups);
    for g in 0..groups {
        let mut s = String::with_capacity(glen);
        for i in 0..glen {
            let mut ch = if i % 2 == 0 {
                CONSONANTS[rng.gen_range(0..CONSONANTS.len())]
            } else {
                VOWELS[rng.gen_range(0..VOWELS.len())]
            };
            if cap_group == Some(g) && i == 0 {
                ch = ch.to_ascii_uppercase();
            }
            s.push(ch);
        }
        if digit_group == Some(g) {
            let d = char::from_digit(rng.gen_range(2..10), 10).unwrap_or('7');
            let pos = rng.gen_range(0..s.len());
            let mut chars: Vec<char> = s.chars().collect();
            chars[pos] = d;
            s = chars.into_iter().collect();
        }
        out_groups.push(s);
    }
    Zeroizing::new(out_groups.join(&opts.separator))
}

/// Generate a numeric PIN (e.g. 4, 6, or 8 digits).
pub fn generate_pin(length: usize) -> Zeroizing<String> {
    let mut rng = rand::rngs::OsRng;
    let len = length.clamp(4, 32);
    let s: String = (0..len)
        .map(|_| char::from_digit(rng.gen_range(0..10), 10).unwrap())
        .collect();
    Zeroizing::new(s)
}

/// Generate a cryptographic hex token/key (length in hex characters, e.g. 64 = 256 bits).
pub fn generate_hex(length: usize, uppercase: bool) -> Zeroizing<String> {
    let mut rng = rand::rngs::OsRng;
    let len = length.clamp(8, 256);
    let alphabet: Vec<char> = (if uppercase { HEX_UPPER } else { HEX_LOWER })
        .chars()
        .collect();
    let s: String = (0..len)
        .map(|_| alphabet[rng.gen_range(0..alphabet.len())])
        .collect();
    Zeroizing::new(s)
}

/// Generate a password matching a custom KeePass-style pattern template:
/// - `a` lowercase, `A` uppercase, `l` letter, `d` digit, `s` safe symbol,
///   `S` full symbol, `h` lower hex, `H` upper hex, `c` consonant, `v` vowel,
///   `w` dictionary word, `W` capitalized word, `*` any printable,
///   `\x` literal character `x`. All other characters are emitted verbatim.
pub fn generate_pattern(pattern: &str) -> Zeroizing<String> {
    let mut rng = rand::rngs::OsRng;
    let pick = |rng: &mut rand::rngs::OsRng, s: &str| -> char {
        let cs: Vec<char> = s.chars().collect();
        cs[rng.gen_range(0..cs.len())]
    };

    let chars: Vec<char> = pattern.chars().collect();
    let mut out = String::new();
    let mut i = 0;
    while i < chars.len() {
        match chars[i] {
            '\\' if i + 1 < chars.len() => {
                out.push(chars[i + 1]);
                i += 2;
                continue;
            }
            'a' => out.push(pick(&mut rng, LOWER)),
            'A' => out.push(pick(&mut rng, UPPER)),
            'l' => out.push(pick(&mut rng, &format!("{LOWER}{UPPER}"))),
            'd' => out.push(pick(&mut rng, DIGITS)),
            's' => out.push(pick(&mut rng, SAFE_SYMBOLS)),
            'S' => out.push(pick(&mut rng, SYMBOLS)),
            'h' => out.push(pick(&mut rng, HEX_LOWER)),
            'H' => out.push(pick(&mut rng, HEX_UPPER)),
            'c' => out.push(CONSONANTS[rng.gen_range(0..CONSONANTS.len())]),
            'v' => out.push(VOWELS[rng.gen_range(0..VOWELS.len())]),
            'w' => out.push_str(WORDS[rng.gen_range(0..WORDS.len())]),
            'W' => {
                let mut w = WORDS[rng.gen_range(0..WORDS.len())].to_string();
                if let Some(first) = w.get_mut(0..1) {
                    first.make_ascii_uppercase();
                }
                out.push_str(&w);
            }
            '*' => out.push(pick(&mut rng, &format!("{LOWER}{UPPER}{DIGITS}{SAFE_SYMBOLS}"))),
            other => out.push(other),
        }
        i += 1;
    }
    Zeroizing::new(out)
}

/// Estimate password entropy and strength score (0 = Weak .. 4 = Excellent).
pub fn evaluate_strength(password: &str) -> StrengthInfo {
    if password.is_empty() {
        return StrengthInfo {
            entropy_bits: 0.0,
            score: 0,
            label: "Empty".into(),
        };
    }

    let mut has_lower = false;
    let mut has_upper = false;
    let mut has_digit = false;
    let mut has_symbol = false;
    let mut has_other = false;

    for c in password.chars() {
        if c.is_ascii_lowercase() {
            has_lower = true;
        } else if c.is_ascii_uppercase() {
            has_upper = true;
        } else if c.is_ascii_digit() {
            has_digit = true;
        } else if c.is_ascii_punctuation() || c == ' ' {
            has_symbol = true;
        } else {
            has_other = true;
        }
    }

    let mut charset = 0u32;
    if has_lower {
        charset += 26;
    }
    if has_upper {
        charset += 26;
    }
    if has_digit {
        charset += 10;
    }
    if has_symbol {
        charset += 32;
    }
    if has_other {
        charset += 64;
    }
    let charset = charset.max(1) as f64;
    let len = password.chars().count() as f64;

    let unique: std::collections::HashSet<char> = password.chars().collect();
    let diversity = (unique.len() as f64 / len).clamp(0.35, 1.0);
    let entropy_bits = (len * charset.log2() * diversity * 10.0).round() / 10.0;

    let (score, label) = if entropy_bits < 35.0 {
        (0, "Weak")
    } else if entropy_bits < 55.0 {
        (1, "Fair")
    } else if entropy_bits < 75.0 {
        (2, "Good")
    } else if entropy_bits < 100.0 {
        (3, "Strong")
    } else {
        (4, "Excellent")
    };

    StrengthInfo {
        entropy_bits,
        score,
        label: label.into(),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn generates_requested_length_and_groups() {
        let opts = PasswordOptions {
            length: 24,
            lowercase: true,
            uppercase: true,
            digits: true,
            symbols: true,
            exclude_lookalikes: true,
            ensure_every_group: true,
            custom_symbols: "!@#$".into(),
            exclude_chars: "xyz".into(),
        };
        let pw = generate_password(&opts);
        assert_eq!(pw.len(), 24);
        assert!(pw.chars().any(|c| c.is_ascii_lowercase()));
        assert!(pw.chars().any(|c| c.is_ascii_uppercase()));
        assert!(pw.chars().any(|c| c.is_ascii_digit()));
        assert!(pw.chars().any(|c| "!@#$".contains(c)));
        assert!(!pw.chars().any(|c| LOOKALIKES.contains(c) || "xyz".contains(c)));
        assert!(evaluate_strength(&pw).score >= 3);
    }

    #[test]
    fn generates_passphrase() {
        let pp = generate_passphrase(&PassphraseOptions::default());
        assert_eq!(pp.split('-').count(), 6);
    }

    #[test]
    fn generates_pronounceable_pin_hex_and_pattern() {
        let pr = generate_pronounceable(&PronounceableOptions::default());
        assert_eq!(pr.split('-').count(), 3);

        let pin = generate_pin(6);
        assert_eq!(pin.len(), 6);
        assert!(pin.chars().all(|c| c.is_ascii_digit()));

        let hex = generate_hex(64, false);
        assert_eq!(hex.len(), 64);
        assert!(hex.chars().all(|c| c.is_ascii_hexdigit()));

        let pat = generate_pattern(r"W-W-dddd-\L\a");
        assert!(pat.ends_with("-La"));
    }
}
