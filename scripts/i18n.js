'use strict';

/**
 * 双语站点：切换入口 + hreflang
 *
 * 语言隔离靠构建配置实现，不在这里做：
 *   英文站（默认，根 /）  _config.yml     忽略 _posts/zh/**
 *   中文站（子路径 /zh/）  _config.zh.yml  忽略 _posts/en/**，输出到 public_zh
 *
 * 本脚本只负责给每个渲染出的 HTML 注入右下角的 EN / 中文 切换胶囊，
 * 并补上 hreflang 互链和 canonical。
 */

var PILL_CLASS = 'hexo-lang-switch';

function isZh(lang) {
  return /^zh/i.test(String(lang || ''));
}

hexo.extend.filter.register('after_render:html', function (str, data) {
  var path = (data && data.path) || '';
  if (!/\.html$/i.test(path)) return str;

  var zhBuild = isZh(hexo.config.language);
  var siteUrl = String(hexo.config.url || '').replace(/\/+$/, '');
  var enUrl = zhBuild ? siteUrl.replace(/\/zh$/i, '') : siteUrl;
  var zhUrl = enUrl + '/zh';

  // index.html -> ''，archives/index.html -> 'archives/'
  var rel = path.replace(/index\.html$/i, '');
  if (/\.html$/i.test(rel)) rel = ''; // 404 之类的独立页，退回首页
  var suffix = rel ? (rel.slice(-1) === '/' ? rel : rel + '/') : '';

  // 站内切换一律用相对路径：换域名（github.io → 自定义域名）时不会指错地方
  var enTarget = '/' + suffix;
  var zhTarget = '/zh/' + suffix;
  var enAbs = enUrl + '/' + suffix;
  var zhAbs = zhUrl + '/' + suffix;
  var cur = zhBuild ? zhAbs : enAbs;

  var pill =
    '<div class="' +
    PILL_CLASS +
    '" role="group" aria-label="Language">' +
    '<a href="' +
    enTarget +
    '" hreflang="en" lang="en"' +
    (zhBuild ? '' : ' class="is-active" aria-current="true"') +
    '>EN</a>' +
    '<a href="' +
    zhTarget +
    '" hreflang="zh-CN" lang="zh-CN"' +
    (zhBuild ? ' class="is-active" aria-current="true"' : '') +
    '>中文</a>' +
    '</div>' +
    '<style>' +
    '.' +
    PILL_CLASS +
    '{position:fixed;right:14px;bottom:14px;z-index:9999;display:flex;align-items:center;gap:2px;' +
    'padding:3px;border-radius:999px;background:rgba(20,20,24,.78);border:1px solid rgba(255,255,255,.16);' +
    'box-shadow:0 6px 20px rgba(0,0,0,.25);-webkit-backdrop-filter:blur(8px);backdrop-filter:blur(8px);' +
    'font:500 12px/1 -apple-system,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif}' +
    '.' +
    PILL_CLASS +
    ' a{padding:6px 11px;border-radius:999px;color:rgba(255,255,255,.72);text-decoration:none;' +
    'transition:background .18s,color .18s}' +
    '.' +
    PILL_CLASS +
    ' a:hover{color:#fff;background:rgba(255,255,255,.14)}' +
    '.' +
    PILL_CLASS +
    ' a.is-active{background:#fff;color:#111}' +
    '@media(max-width:480px){.' +
    PILL_CLASS +
    '{right:10px;bottom:10px}}' +
    '</style>';

  var out = str.replace(/<html([^>]*?)\slang="[^"]*"/i, '<html$1 lang="' + (zhBuild ? 'zh-CN' : 'en') + '"');

  var head =
    '<link rel="alternate" hreflang="en" href="' + enAbs + '">' +
    '<link rel="alternate" hreflang="zh-CN" href="' + zhAbs + '">' +
    '<link rel="alternate" hreflang="x-default" href="' + enAbs + '">' +
    '<link rel="canonical" href="' + cur + '">';
  out = /<\/head>/i.test(out) ? out.replace(/<\/head>/i, head + '</head>') : out;

  return /<\/body>/i.test(out) ? out.replace(/<\/body>/i, pill + '</body>') : out + pill;
});
