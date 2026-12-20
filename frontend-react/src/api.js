// src/api.js — every backend call in one place (docs/api_spec.md is
// the contract). Same-origin when VITE_API_URL is empty (the C server
// serves this build); set VITE_API_URL to the backend URL on hosts
// like Vercel that only serve the static files.

const API_BASE = (import.meta.env.VITE_API_URL || '').replace(/\/+$/, '');

async function request(path, options = {}) {
  const ctrl = new AbortController();
  const t = setTimeout(() => ctrl.abort(), 5000);
  try {
    const res = await fetch(`${API_BASE}${path}`, { ...options, signal: ctrl.signal });
    if (!res.ok) {
      const body = await res.json().catch(() => ({}));
      throw new Error(body.error || `HTTP ${res.status}`);
    }
    return await res.json();
  } finally {
    clearTimeout(t);
  }
}

export const apiGet = (path) => request(path);

export const apiPost = (path, body) =>
  request(path, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body ?? {}),
  });

export const apiDelete = (path, body) =>
  request(path, {
    method: 'DELETE',
    headers: body ? { 'Content-Type': 'application/json' } : undefined,
    body: body ? JSON.stringify(body) : undefined,
  });

export const api = {
  health: () => apiGet('/api/health'),
  social: () => apiGet('/api/social'),
  addUser: (name) => apiPost('/api/social/users', { name }),
  addFriendship: (user1, user2) => apiPost('/api/social/friendships', { user1, user2 }),
  removeFriendship: (user1, user2) => apiDelete('/api/social/friendships', { user1, user2 }),
  removeUser: (id) => apiDelete(`/api/social/users/${id}`),
  friends: (id) => apiGet(`/api/social/users/${id}/friends`),
  within: (id, hops) => apiGet(`/api/social/users/${id}/within/${hops}`),
  connected: (a, b) => apiGet(`/api/social/users/${a}/connected/${b}`),
  groups: () => apiGet('/api/social/groups'),
};
