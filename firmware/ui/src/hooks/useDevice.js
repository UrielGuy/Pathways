import { useEffect, useRef, useState } from 'react';

// Maintains a live WebSocket to the device. Returns the latest state snapshot
// and a connection flag. Reconnects with backoff on drop.
export function useDevice() {
  const [state, setState] = useState(null);
  const [connected, setConnected] = useState(false);
  const wsRef = useRef(null);
  const reconnectRef = useRef(null);

  useEffect(() => {
    let cancelled = false;
    let attempt = 0;

    function connect() {
      if (cancelled) return;
      const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
      const url = `${proto}//${location.host}/ws`;
      const ws = new WebSocket(url);
      wsRef.current = ws;

      ws.onopen = () => {
        attempt = 0;
        setConnected(true);
      };
      ws.onmessage = (ev) => {
        try { setState(JSON.parse(ev.data)); } catch {}
      };
      ws.onerror = () => { try { ws.close(); } catch {} };
      ws.onclose = () => {
        setConnected(false);
        wsRef.current = null;
        const delay = Math.min(5000, 500 * Math.pow(1.6, attempt++));
        reconnectRef.current = setTimeout(connect, delay);
      };
    }

    connect();
    return () => {
      cancelled = true;
      if (reconnectRef.current) clearTimeout(reconnectRef.current);
      try { wsRef.current?.close(); } catch {}
    };
  }, []);

  return { state, connected };
}
