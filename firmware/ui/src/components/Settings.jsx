import React, { useEffect, useState } from 'react';
import { api } from '../api';

const FIELDS = [
  { key: 'minIntervalMs',        label: 'Event interval min (ms)',  step: 50,  min: 50,  max: 10000 },
  { key: 'maxIntervalMs',        label: 'Event interval max (ms)',  step: 50,  min: 50,  max: 10000 },
  { key: 'flipProbability',      label: 'Flip probability (0-1)',   step: 0.05, min: 0,   max: 1, float: true },
  { key: 'minFlips',             label: 'Min flips per event',      step: 1,   min: 1,   max: 16 },
  { key: 'maxFlips',             label: 'Max flips per event',      step: 1,   min: 1,   max: 16 },
  { key: 'transitionDurationMs', label: 'Transition duration (ms)', step: 100, min: 200, max: 10000 },
  { key: 'leftTicks',            label: 'Servo LEFT ticks',         step: 1,   min: 0,   max: 1023 },
  { key: 'rightTicks',           label: 'Servo RIGHT ticks',        step: 1,   min: 0,   max: 1023 },
];

export default function SettingsPanel({ state }) {
  const [draft, setDraft] = useState(state.settings);

  // Keep draft in sync if server-side values change.
  useEffect(() => {
    setDraft(state.settings);
  }, [state.settings]);

  const dirty = FIELDS.some(({ key }) => draft[key] !== state.settings[key]);

  function update(key, raw, isFloat) {
    const v = isFloat ? parseFloat(raw) : parseInt(raw, 10);
    if (Number.isNaN(v)) return;
    setDraft((d) => ({ ...d, [key]: v }));
  }

  async function commit() {
    const patch = {};
    for (const { key } of FIELDS) {
      if (draft[key] !== state.settings[key]) patch[key] = draft[key];
    }
    if (Object.keys(patch).length) await api.setSettings(patch);
  }

  return (
    <section className="card">
      <h2 className="card-title">Settings</h2>
      <div className="space-y-2 text-sm">
        {FIELDS.map((f) => (
          <div key={f.key} className="flex items-center justify-between gap-3">
            <label className="text-zinc-400 text-xs">{f.label}</label>
            <input
              type="number"
              className="input w-24 text-right"
              value={draft[f.key] ?? ''}
              step={f.step}
              min={f.min}
              max={f.max}
              onChange={(e) => update(f.key, e.target.value, f.float)}
            />
          </div>
        ))}
      </div>
      <button
        className="btn-primary w-full mt-4"
        onClick={commit}
        disabled={!dirty}
      >
        {dirty ? 'Apply changes' : 'No changes'}
      </button>
    </section>
  );
}
