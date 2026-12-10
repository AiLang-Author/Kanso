(function () {
  const page = window.wrappedJSObject;
  if (!page) {
    return;
  }

  function block(name) {
    const Ctor = page[name];
    if (!Ctor || !Ctor.prototype || Ctor.prototype.__renkuNoWebGL) {
      return;
    }
    const orig = Ctor.prototype.getContext;
    if (typeof orig !== "function") {
      return;
    }
    const wrapped = exportFunction(function (type) {
      const kind = type == null ? "" : String(type).toLowerCase();
      if (
        kind === "webgl" ||
        kind === "webgl2" ||
        kind === "experimental-webgl" ||
        kind === "experimental-webgl2"
      ) {
        return null;
      }
      return orig.apply(this, arguments);
    }, page);
    Ctor.prototype.getContext = wrapped;
    Ctor.prototype.__renkuNoWebGL = true;
  }

  block("HTMLCanvasElement");
  block("OffscreenCanvas");
})();
