/**
 * Cardputer LeetCode proxy — Cloudflare Worker
 *
 * Forwards GraphQL requests to leetcode.com with browser-like headers,
 * bypassing Cloudflare's bot detection that blocks ESP32 directly.
 *
 * Deploy:
 *   npx wrangler deploy
 * Then set PROXY_URL in src/config.h to your worker URL.
 */

const LEETCODE_GQL = "https://leetcode.com/graphql";

const FORWARD_HEADERS = {
  "Content-Type":   "application/json",
  "Accept":         "application/json",
  "Origin":         "https://leetcode.com",
  "Referer":        "https://leetcode.com/",
  "Accept-Language":"en-US,en;q=0.9",
  "User-Agent":
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) " +
    "AppleWebKit/537.36 (KHTML, like Gecko) " +
    "Chrome/124.0.0.0 Safari/537.36",
};

export default {
  async fetch(request) {
    if (request.method === "OPTIONS") {
      return new Response(null, {
        headers: {
          "Access-Control-Allow-Origin":  "*",
          "Access-Control-Allow-Methods": "POST, OPTIONS",
          "Access-Control-Allow-Headers": "Content-Type",
        },
      });
    }

    if (request.method !== "POST") {
      return new Response("POST only", { status: 405 });
    }

    const body = await request.text();

    const headers = { ...FORWARD_HEADERS };
    const session = request.headers.get("X-LC-Session");
    if (session) headers["Cookie"] = `LEETCODE_SESSION=${session}`;

    const upstream = await fetch(LEETCODE_GQL, {
      method:  "POST",
      headers,
      body,
    });

    const text = await upstream.text();

    return new Response(text, {
      status:  upstream.status,
      headers: {
        "Content-Type":                "application/json",
        "Access-Control-Allow-Origin": "*",
      },
    });
  },
};
