//! Standalone zero-dependency CLI for Latch (`latch-cli`).
//!
//! Speaks directly to `.kdbx` vaults, live 2FA/TOTP codes, custom password
//! generation, entry history, and Hearth/rclone cloud sync with zero Qt or
//! desktop toolkit dependencies.

fn main() {
    latch_core::security::harden_process();

    let args: Vec<String> = std::env::args().skip(1).collect();
    let Some(cmd) = args.first() else {
        print!("{}", latch_cli::CLI_USAGE);
        return;
    };

    match cmd.as_str() {
        "-h" | "--help" | "help" => {
            print!("{}", latch_cli::CLI_USAGE);
            return;
        }
        "-V" | "--version" => {
            println!("latch-cli {}", env!("CARGO_PKG_VERSION"));
            return;
        }
        _ => {}
    }

    if let Err(e) = latch_cli::run_standalone(cmd, args[1..].to_vec()) {
        eprintln!("latch-cli: {e:#}");
        std::process::exit(1);
    }
}
