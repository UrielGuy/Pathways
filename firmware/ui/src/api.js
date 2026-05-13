async function postJson(path, body) {
  const res = await fetch(path, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body ?? {}),
  });
  const text = await res.text();
  let data = null;
  try { data = text ? JSON.parse(text) : null; } catch {}
  if (!res.ok) throw new Error(data?.error || `POST ${path} ${res.status}`);
  return data;
}

export const api = {
  setCell:        (index, state)  => postJson('/api/cell', { index, state }),
  toggleCell:     (index)         => postJson('/api/cell', { index, state: 'toggle' }),
  setAll:         (state)         => postJson('/api/all', { state }),
  setMode:        (mode)          => postJson('/api/mode', { mode }),
  setSettings:    (patch)         => postJson('/api/settings', patch),
  saveMatrix:     (name)          => postJson('/api/matrices/save', { name }),
  deleteMatrix:   (name)          => postJson('/api/matrices/delete', { name }),
  loadMatrix:     (name)          => postJson('/api/matrices/load', { name }),
  runDiagnostics: ()              => postJson('/api/diagnostics'),
};
