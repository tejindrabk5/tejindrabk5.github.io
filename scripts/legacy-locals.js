/*
 * 兼容老主题：Hexo 7 起不再把 lodash 作为 `_` 注入模板 locals，
 * 而 indigo 这类老主题里写着 `<%- _.template(...) %>`，会报 `_ is not defined`。
 * 这里用 template_locals 过滤器把 `_` 补回去，不改主题源码。
 */
const _ = require('lodash');

hexo.extend.filter.register('template_locals', function (locals) {
  if (!locals._) locals._ = _;
  return locals;
});
