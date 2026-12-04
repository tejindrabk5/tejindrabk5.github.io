---
title: 你好，世界
date: 2026-12-04 10:00:00
lang: zh-CN
---

欢迎来到我的站点。这个博客用 [Hexo](https://hexo.io/) 生成，源码仓库一更新，GitHub Actions 就会自动构建并发布到 GitHub Pages。

站点是双语的：**英文为默认语言**，中文版放在 `/zh/` 路径下。任意页面右下角都有一个 **EN / 中文** 切换按钮。

## 写一篇新文章

```bash
hexo new "文章标题"
```

然后推送源码仓库：

```bash
git add -A && git commit -m "post: 文章标题" && git push
```

一两分钟内自动构建上线，不需要手动部署。

## 为文章加英文版

再建一个文件，让 front-matter 指向同一个 permalink，并写上 `lang: en`：

```yaml
---
title: Hello World
date: 2026-12-04 10:00:00
lang: en
---
```

语言切换是按 URL 配对的，所以两个版本必须共用同一个 permalink。没写 `lang` 的文章会在两种语言下都显示。
