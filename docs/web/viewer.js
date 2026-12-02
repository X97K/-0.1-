(function () {
  var el = document.querySelector("article.md[data-src]");
  if (!el) return;

  var path = location.pathname.split("/").pop() || "index.html";
  document.querySelectorAll("nav a").forEach(function (a) {
    if (a.getAttribute("href") === path) a.classList.add("active");
  });

  if (!window.marked) {
    el.innerHTML = '<p class="loading">Markdown 渲染组件加载失败，请刷新页面重试。</p>';
    return;
  }
  marked.setOptions({ gfm: true, breaks: true });

  fetch(el.dataset.src)
    .then(function (r) {
      if (!r.ok) throw new Error(r.status);
      return r.text();
    })
    .then(function (text) {
      el.innerHTML = marked.parse(text);
    })
    .catch(function (err) {
      el.innerHTML = '<p class="loading">文档加载失败（' + err.message + '）。请确认 web/ 目录下的 md 文件已上传。</p>';
    });
})();
