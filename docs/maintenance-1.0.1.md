# FelisBattery 1.0.1 — maintenance verification

Baseline: v1.0.0 / eb56fe3; maintenance branch starts at b6b37fe (Harpoon QR preserved). No device test or SDK build is claimed here.

| ID | Candidate change | Required verification |
|---|---|---|
| BAT-01 | Sailjail enabled, empty extra permissions | Launch via normal application icon, compare all four power-supply paths and raw technical data to baseline; clipboard, About links, cover. Do not weaken global policy. |
| BAT-02 | Missing and malformed numerical data stay unavailable; valid zero is distinct | Host fixture tests; compare real charge, current, voltage, temperatures, cycles and condition. |
| BAT-03 | Four uevent reads per regular refresh; 2 s active, 10 s inactive, stopped if suspended | Compare live updates and cover, resume, screen lock; ensure no full dump during ordinary polling. |
| BAT-04 | Raw snapshot and privacy-filtered export generated on demand; technical page has Refresh | Open, refresh, copy, reopen and check fresh values. |
| BAT-05 | Version supplied by RPM; filtered export and plain text | About, copied diagnostics, verify private fields absent while raw local data is intact. |
| BAT-06 | GPL license packaged; native hardening flags; tests | Clean SDK build, RPM contents, SHA256 and ELF checks; installation/upgrade/rollback and charging regressions. |

Device test: use existing v1.0.0 RPM as rollback. Record baseline values when disconnected and attached to a charger, then repeat with candidate in the launcher (not an unsandboxed command). Verify direct and standard charging if available; full/connected-not-charging state when practical; missing driver data must not be reported as zero. Check the same kernel-reported capacity warning and Czech UI, including Refresh. Do not infer direct charging capability if the hardware does not enter it.

Host tests: see README. Actual device and SDK results remain pending. Tag/release only after approval.
