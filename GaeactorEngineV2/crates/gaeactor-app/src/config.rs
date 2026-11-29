use std::{env, net::SocketAddr};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HttpConfig {
    pub host: String,
    pub port: String,
}

impl HttpConfig {
    pub fn from_env() -> Self {
        Self::from_env_with(|key| env::var(key).ok())
    }

    pub fn from_env_with(mut read_env: impl FnMut(&str) -> Option<String>) -> Self {
        Self {
            host: read_env("GAEACTOR_HTTP_HOST").unwrap_or_else(|| "0.0.0.0".to_string()),
            port: read_env("GAEACTOR_HTTP_PORT").unwrap_or_else(|| "18080".to_string()),
        }
    }

    pub fn bind_addr(&self) -> anyhow::Result<SocketAddr> {
        Ok(format!("{}:{}", self.host, self.port).parse()?)
    }
}

#[cfg(test)]
mod tests {
    use super::HttpConfig;

    #[test]
    fn http_config_uses_defaults_when_env_is_missing() {
        let config = HttpConfig::from_env_with(|_| None);
        assert_eq!(config.host, "0.0.0.0");
        assert_eq!(config.port, "18080");
    }

    #[test]
    fn http_config_reads_overrides_from_env_reader() {
        let config = HttpConfig::from_env_with(|key| match key {
            "GAEACTOR_HTTP_HOST" => Some("127.0.0.1".to_string()),
            "GAEACTOR_HTTP_PORT" => Some("19090".to_string()),
            _ => None,
        });

        assert_eq!(config.host, "127.0.0.1");
        assert_eq!(config.port, "19090");
        assert_eq!(
            config
                .bind_addr()
                .expect("bind addr should parse")
                .to_string(),
            "127.0.0.1:19090"
        );
    }
}
