---
title: Hello World
date: 2026-12-04 10:00:00
lang: en
---

Welcome to my site. This blog runs on [Hexo](https://hexo.io/) and is deployed to GitHub Pages automatically whenever the source repository is updated.

The site is bilingual: **English is the default**, and a Chinese version lives under `/zh/`. Use the small **EN / 中文** switch at the bottom-right corner of any page.

## Writing a new post

```bash
hexo new "My New Post"
```

Then push the source repository:

```bash
git add -A && git commit -m "post: my new post" && git push
```

GitHub Actions builds the site and publishes it within a minute or two — no manual deploy step.

## Adding a Chinese version of a post

Create a second file whose front-matter points at the same permalink and sets `lang: zh-CN`:

```yaml
---
title: 你好，世界
date: 2026-12-04 10:00:00
permalink: 2026/12/04/hello-world/
lang: zh-CN
---
```

The language switch pairs pages by URL, so the two versions must share the same permalink. Posts without a `lang` field are shown in both languages.
