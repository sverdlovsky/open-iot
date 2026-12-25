use anyhow::{bail, Context, Result};
use std::env;

pub const HTTP_PORT: u16 = 4545;
pub const NODE_PORT: u16 = 45454;

#[derive(Clone, Debug)]
pub struct Config {
    pub database_url: Option<String>,
    pub listen_ipv4: bool,
    pub listen_ipv6: bool,
}

impl Config {
    pub fn from_env() -> Result<Self> {
        let listen_ipv4 = parse_bool_env("LISTEN_IPV4", true)?;
        let listen_ipv6 = parse_bool_env("LISTEN_IPV6", true)?;
        if !listen_ipv4 && !listen_ipv6 {
            bail!("Both LISTEN_IPV4 and LISTEN_IPV6 are disabled");
        }

        let use_udp = parse_bool_env("USE_UDP", false)?;
        if use_udp {
            bail!("USE_UDP=true is not supported; MVP uses TCP");
        }

        let database_url = env::var("DATABASE_URL")
            .ok()
            .map(|value| value.trim().to_owned())
            .filter(|value| !value.is_empty());

        Ok(Self {
            database_url,
            listen_ipv4,
            listen_ipv6,
        })
    }
}

fn parse_bool_env(name: &str, default: bool) -> Result<bool> {
    match env::var(name) {
        Ok(value) if value.eq_ignore_ascii_case("true") => Ok(true),
        Ok(value) if value.eq_ignore_ascii_case("false") => Ok(false),
        Ok(value) => {
            bail!("Environment variable {name} must be true or false, got {value:?}")
        }
        Err(env::VarError::NotPresent) => Ok(default),
        Err(err) => Err(err).with_context(|| format!("Invalid environment variable {name}")),
    }
}
