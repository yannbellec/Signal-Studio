/**
 * Signal Studio card editor bridge v1.
 * WebView skins may only read/write manifest-declared params by key and receive render events.
 */
(function () {
  if (window.__signalStudioCardEditor)
    return;

  const BRIDGE_VERSION = 1;
  const listeners = [];

  function emitNative(event, payload) {
    if (window.__JUCE__ && window.__JUCE__.backend && window.__JUCE__.backend.emitEvent)
      window.__JUCE__.backend.emitEvent(event, payload || {});
  }

  window.__signalStudioCardEditor = {
    bridgeVersion: BRIDGE_VERSION,

    /** Called by core after page load. */
    ready() {
      emitNative("ssCardReady", { bridge_version: BRIDGE_VERSION });
    },

    /** Write a single manifest param by key. Rejected if key is not declared. */
    setParam(key, value) {
      emitNative("ssCardSetParam", {
        bridge_version: BRIDGE_VERSION,
        key: String(key),
        value: value
      });
    },

    /** Subscribe to inbound state/render messages from core. Returns unsubscribe fn. */
    onMessage(callback) {
      if (typeof callback !== "function")
        return function () {};
      listeners.push(callback);
      return function () {
        const i = listeners.indexOf(callback);
        if (i >= 0)
          listeners.splice(i, 1);
      };
    },

    /** @private — invoked by core via evaluateJavascript. */
    receiveMessage(msg) {
      if (!msg || msg.bridge_version !== BRIDGE_VERSION)
        return;
      for (const cb of listeners)
        cb(msg);
    }
  };

  if (document.readyState === "loading")
    document.addEventListener("DOMContentLoaded", function () { window.__signalStudioCardEditor.ready(); });
  else
    window.__signalStudioCardEditor.ready();
})();
