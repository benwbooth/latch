//! Linux session quick-unlock authentication. Never supplies a KDBX key itself.
use anyhow::{bail, Result};

pub fn supported() -> bool {
    cfg!(target_os = "linux")
}

/// Authenticate explicitly using one method; a failed scan never falls back silently.
pub fn authenticate(method: &str) -> Result<()> {
    #[cfg(target_os = "linux")]
    {
        let rt = tokio::runtime::Builder::new_current_thread()
            .enable_all()
            .build()?;
        rt.block_on(async {
            match method {
                "polkit" => linux::polkit().await,
                "fingerprint" => linux::fingerprint().await,
                _ => bail!("Unknown unlock method."),
            }
        })
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = method;
        bail!("System authentication quick unlock is only supported on Linux.")
    }
}

#[cfg(target_os = "linux")]
mod linux {
    use super::*;
    use anyhow::{anyhow, Context};
    use futures_lite::StreamExt;
    use std::{collections::HashMap, time::Duration};
    use zbus::{
        zvariant::{OwnedObjectPath, Value},
        Connection, Proxy,
    };

    pub async fn polkit() -> Result<()> {
        let conn = Connection::system()
            .await
            .context("Connect to the system bus")?;
        let proxy = Proxy::new(
            &conn,
            "org.freedesktop.PolicyKit1",
            "/org/freedesktop/PolicyKit1/Authority",
            "org.freedesktop.PolicyKit1.Authority",
        )
        .await?;
        check_authorization(&conn, &proxy, 1).await
    }

    pub(super) async fn check_authorization(
        conn: &Connection,
        proxy: &Proxy<'_>,
        flags: u32,
    ) -> Result<()> {
        // Bind authorization to this bus connection, avoiding PID reuse races.
        let subject = (
            "system-bus-name",
            HashMap::from([(
                "name",
                Value::from(
                    conn.unique_name()
                        .ok_or_else(|| anyhow!("No bus identity"))?
                        .as_str(),
                ),
            )]),
        );
        let result: (bool, bool, HashMap<String, String>) = tokio::time::timeout(
            Duration::from_secs(120),
            proxy.call(
                "CheckAuthorization",
                &(
                    subject,
                    "io.github.benwbooth.latch.unlock",
                    HashMap::<&str, &str>::new(),
                    flags,
                    "",
                ),
            ),
        )
        .await
        .context("System authentication timed out")?
        .context("System authentication unavailable; check the Latch polkit policy and desktop authentication agent")?;
        if !result.0 {
            bail!("System authentication was cancelled or denied.");
        }
        Ok(())
    }

    pub async fn fingerprint() -> Result<()> {
        let conn = Connection::system()
            .await
            .context("Connect to the system bus")?;
        let manager = Proxy::new(
            &conn,
            "net.reactivated.Fprint",
            "/net/reactivated/Fprint/Manager",
            "net.reactivated.Fprint.Manager",
        )
        .await
        .context("fprintd is unavailable")?;
        let path: OwnedObjectPath = manager
            .call("GetDefaultDevice", &())
            .await
            .context("No fingerprint reader available")?;
        let device = Proxy::new(
            &conn,
            "net.reactivated.Fprint",
            path,
            "net.reactivated.Fprint.Device",
        )
        .await?;
        verify_device(&device, Duration::from_secs(30)).await
    }

    pub(super) async fn verify_device(device: &Proxy<'_>, timeout: Duration) -> Result<()> {
        // Empty username means the authenticated bus caller, never $USER.
        device
            .call::<_, _, ()>("Claim", &("",))
            .await
            .context("Cannot claim fingerprint reader")?;
        let result = tokio::time::timeout(timeout, async {
            let mut signals = device.receive_signal("VerifyStatus").await?;
            device.call::<_, _, ()>("VerifyStart", &("any",)).await?;
            while let Some(signal) = signals.next().await {
                let (status, done): (String, bool) = signal.body().deserialize()?;
                if status == "verify-match" { return Ok(()); }
                if done || status == "verify-no-match" {
                    bail!("Fingerprint verification failed: {status}. Try again or use your master password.");
                }
            }
            bail!("Fingerprint reader disconnected.")
        }).await.context("Fingerprint verification timed out").and_then(|r| r);
        // Always stop and release, including timeout, malformed signals and start errors.
        let _ = device.call::<_, _, ()>("VerifyStop", &()).await;
        let _ = device.call::<_, _, ()>("Release", &()).await;
        result
    }
}

#[cfg(all(test, target_os = "linux"))]
mod tests {
    use super::linux::verify_device;
    use std::{
        sync::{
            atomic::{AtomicUsize, Ordering},
            Arc,
        },
        time::Duration,
    };
    use zbus::{object_server::SignalEmitter, Connection, Proxy};

    struct Reader {
        status: Option<(&'static str, bool)>,
        cleanup: Arc<AtomicUsize>,
    }

    #[zbus::interface(name = "net.reactivated.Fprint.Device")]
    impl Reader {
        fn claim(&self, username: &str) {
            assert_eq!(username, "");
        }
        async fn verify_start(
            &self,
            finger: &str,
            #[zbus(signal_emitter)] emitter: SignalEmitter<'_>,
        ) -> zbus::fdo::Result<()> {
            assert_eq!(finger, "any");
            if let Some((status, done)) = self.status {
                Self::verify_status(&emitter, status, done).await?;
            }
            Ok(())
        }
        fn verify_stop(&self) {
            self.cleanup.fetch_add(1, Ordering::SeqCst);
        }
        fn release(&self) {
            self.cleanup.fetch_add(1, Ordering::SeqCst);
        }
        #[zbus(signal)]
        async fn verify_status(
            emitter: &SignalEmitter<'_>,
            result: &str,
            done: bool,
        ) -> zbus::Result<()>;
    }

    // Run under dbus-run-session, so these tests never claim real hardware.
    #[tokio::test]
    async fn fingerprint_requires_match_and_always_releases_reader() {
        for status in [
            Some(("verify-match", true)),
            Some(("verify-no-match", false)),
            Some(("verify-unknown-error", true)),
            None,
        ] {
            let cleanup = Arc::new(AtomicUsize::new(0));
            let server = zbus::connection::Builder::session()
                .unwrap()
                .serve_at(
                    "/reader",
                    Reader {
                        status,
                        cleanup: cleanup.clone(),
                    },
                )
                .unwrap()
                .build()
                .await
                .unwrap();
            let client = Connection::session().await.unwrap();
            let device = Proxy::new(
                &client,
                server.unique_name().unwrap().as_str(),
                "/reader",
                "net.reactivated.Fprint.Device",
            )
            .await
            .unwrap();
            let result = verify_device(&device, Duration::from_secs(1)).await;
            assert_eq!(
                result.is_ok(),
                status == Some(("verify-match", true)),
                "{status:?}: {result:?}"
            );
            assert_eq!(cleanup.load(Ordering::SeqCst), 2);
        }
    }
}

#[cfg(all(test, target_os = "linux"))]
mod polkit_tests {
    use super::linux::check_authorization;
    use std::collections::HashMap;
    use zbus::{zvariant::OwnedValue, Connection, Proxy};

    struct Authority {
        authorized: bool,
    }
    #[zbus::interface(name = "org.freedesktop.PolicyKit1.Authority")]
    impl Authority {
        #[zbus(out_args("result"))]
        fn check_authorization(
            &self,
            subject: (String, HashMap<String, OwnedValue>),
            action: &str,
            _details: HashMap<String, String>,
            flags: u32,
            _cancellation_id: &str,
        ) -> ((bool, bool, HashMap<String, String>),) {
            assert_eq!(subject.0, "system-bus-name");
            assert!(subject.1.contains_key("name"));
            assert_eq!(action, "io.github.benwbooth.latch.unlock");
            assert_eq!(flags, 1);
            ((
                self.authorized,
                !self.authorized,
                HashMap::from([("test-detail".into(), "string-valued".into())]),
            ),)
        }
    }

    #[tokio::test]
    async fn decodes_polkit_string_details_and_rejects_denial() {
        for authorized in [true, false] {
            let server = zbus::connection::Builder::session()
                .unwrap()
                .serve_at("/authority", Authority { authorized })
                .unwrap()
                .build()
                .await
                .unwrap();
            let conn = Connection::session().await.unwrap();
            let proxy = Proxy::new(
                &conn,
                server.unique_name().unwrap().as_str(),
                "/authority",
                "org.freedesktop.PolicyKit1.Authority",
            )
            .await
            .unwrap();
            let result = check_authorization(&conn, &proxy, 1).await;
            assert_eq!(result.is_ok(), authorized, "{result:?}");
            if !authorized {
                assert!(result
                    .unwrap_err()
                    .to_string()
                    .contains("cancelled or denied"));
            }
        }
    }

    #[test]
    #[ignore = "requires the user's live system authentication agent"]
    fn live_system_authentication() {
        super::authenticate("polkit").expect("Live polkit authentication must succeed");
    }
}
