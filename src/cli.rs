//! Thin desktop wrapper over the zero-dependency `latch-cli` crate.

use anyhow::Result;

pub use latch_cli::{CLI_USAGE, COMMANDS};

pub fn run(cmd: &str, args: Vec<String>) -> Result<()> {
    latch_cli::run_with_forward(cmd, args, Some(&crate::single::claim_or_forward))
}
