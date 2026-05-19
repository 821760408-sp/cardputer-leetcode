# cardputer-leetcode

LeetCode stats display for the [M5Stack Cardputer](https://docs.m5stack.com/en/core/Cardputer) (ESP32-S3, 240×135).

Fetches problems solved, streak, global rank, and recent submissions from the LeetCode GraphQL API and renders them across three keyboard-navigable screens.

## Screens

| Key | Screen |
|-----|--------|
| Stats `[1/3]` | Easy / Medium / Hard progress bars, total solved, global rank, streak |
| Recent `[2/3]` | Last 5 accepted submissions with language badge |
| Activity `[3/3]` | Large streak counter, active days, E/M/H breakdown, rank |

**Navigation:** `,` previous · `.` next · `R` force refresh · auto-refreshes every 5 min.

## Requirements

- M5Stack Cardputer
- Python 3.x (for PlatformIO venv)
- A free [Cloudflare](https://cloudflare.com) account (proxy worker)
- Your LeetCode profile set to public

## Setup

### 1. Clone and install PlatformIO

```bash
git clone <repo>
cd cardputer-leetcode
python3 -m venv .venv
source .venv/bin/activate   # Windows: .venv\Scripts\activate
pip install platformio
```

### 2. Configure

```bash
cp src/config.h.template src/config.h
```

Edit `src/config.h`:

```c
#define WIFI_SSID     "your_network"
#define WIFI_PASSWORD "your_password"
#define LC_USERNAME   "your_leetcode_handle"   // slug from leetcode.com/u/<handle>
#define PROXY_URL     "https://cardputer-lc-proxy.YOUR_SUBDOMAIN.workers.dev"
```

### 3. Deploy the Cloudflare Worker proxy

LeetCode's GraphQL endpoint blocks ESP32 requests directly (Cloudflare bot detection). The worker forwards requests from a trusted origin.

```bash
cd worker
npx wrangler login      # opens browser — free Cloudflare account
npx wrangler deploy
```

Copy the printed `*.workers.dev` URL into `PROXY_URL` in `src/config.h`.

### 4. Build and flash

Connect the Cardputer via USB-C, then:

```bash
pio run --target upload
pio device monitor      # optional: watch serial log
```

## Project structure

```
src/
  config.h.template   copy to config.h and fill in credentials (git-ignored)
  certs.h             ISRG Root X1 CA cert for workers.dev TLS (valid to 2035)
  leetcode.h/.cpp     GraphQL API client
  ui.h/.cpp           240×135 sprite-based renderer
  main.cpp            WiFi init, keyboard nav, auto-refresh loop
worker/
  index.js            Cloudflare Worker — proxies requests to leetcode.com
  wrangler.toml       Wrangler deployment config
platformio.ini        PlatformIO board config (m5stack-stamps3 / ESP32-S3)
```

## Notes

- **CA certificate** (`src/certs.h`): ISRG Root X1 pinned directly — no system trust store needed on the ESP32. Valid until 2035; update if `workers.dev` migrates away from Let's Encrypt.
- **Session cookie**: `LC_SESSION` is optional. Leave empty for public profile data (solved counts, rank, streak, recent accepted submissions are all public).
- **Username vs email**: `LC_USERNAME` must be your profile handle, not your email.
