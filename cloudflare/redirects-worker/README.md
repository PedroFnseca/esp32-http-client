# Cloudflare Redirects Worker (`esp32httpclient.com`)

Cloudflare Worker that serves true **HTTP 301 Permanent Redirects** at the edge for:

- Legacy `/docs/*` and `/pt/docs/*` URLs
- Removed GraphQL batch pages (`examples/graphql-batch/`, `api/graphqlbatchrequest/`, and `/pt/` + duplicated variants)
- Duplicated paths previously indexed by Search Console (caused by relative `hreflang="x-default"` links)

Non-matching requests pass straight through to the GitHub Pages origin.

## Route

Configured in `wrangler.toml`:

```toml
routes = [
  { pattern = "esp32httpclient.com/*", zone_name = "esp32httpclient.com" }
]
```

Subdomains (such as `esp32-http-stats.esp32httpclient.com`) and unmatched paths (such as `/cdn-cgi/*`) are not affected.

## Manual Deploy (only when approved)

```bash
cd cloudflare/redirects-worker
npx wrangler deploy
```
