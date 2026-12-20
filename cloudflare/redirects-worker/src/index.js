const LEGACY_DOCS_OVERRIDES = {
  "json-parsing": "/guides/esp32-json-parse/",
  "installation": "/getting-started/installation/",
  "api-reference": "/api/",
  "advanced-usage": "/guide/advanced/",
  "related-projects": "/related-libraries/",
  "ai-integration": "/ai-integrations/",
  "crud-operations": "/examples/crud-operations/",
  "http-methods": "/guide/requests/",
  "authentication": "/guide/advanced/",
};

const REMOVED_PAGES = {
  "/examples/graphql-batch": "/examples/graphql-queries/",
  "/api/graphqlbatchrequest": "/api/graphqlrequest/",
};

function stripTrailingSlash(path) {
  return path.length > 1 && path.endsWith("/") ? path.slice(0, -1) : path;
}

function deduplicatePath(path) {
  const segments = path.split("/").filter(Boolean);
  if (segments.length >= 2 && segments.length % 2 === 0 && segments[0] !== "cdn-cgi") {
    const half = segments.length / 2;
    const first = segments.slice(0, half).join("/");
    const second = segments.slice(half).join("/");
    if (first === second) {
      return `/${first}`;
    }
  }
  return path;
}

function resolveRedirect(pathname) {
  const normalized = stripTrailingSlash(pathname);
  if (normalized === "/" || normalized === "/pt" || normalized === "/es" || normalized.startsWith("/cdn-cgi/")) {
    return null;
  }

  const langMatch = normalized.match(/^\/(pt|es)(\/.*)$/);
  const langPrefix = langMatch ? `/${langMatch[1]}` : "";
  const localPath = langMatch ? langMatch[2] : normalized;

  const deduped = deduplicatePath(localPath);
  const wasDuplicated = deduped !== localPath;

  if (deduped.startsWith("/docs/")) {
    const slug = deduped.slice("/docs/".length);
    if (slug) {
      const target = LEGACY_DOCS_OVERRIDES[slug] ?? `/${slug}/`;
      return `${langPrefix}${target}`;
    }
  }

  if (REMOVED_PAGES[deduped]) {
    return `${langPrefix}${REMOVED_PAGES[deduped]}`;
  }

  if (wasDuplicated) {
    return `${langPrefix}${deduped}/`;
  }

  return null;
}

export default {
  async fetch(request) {
    const url = new URL(request.url);
    const targetPath = resolveRedirect(url.pathname);

    if (targetPath) {
      const destination = new URL(targetPath + url.search, url.origin);
      return Response.redirect(destination.toString(), 301);
    }

    return fetch(request);
  },
};
