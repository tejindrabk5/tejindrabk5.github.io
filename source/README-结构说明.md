# 目录约定

- `source/_posts/en/`、`source/_posts/zh/`：英文、中文正文，文件名相同（slug 相同），因为 `permalink` 是 `:name`，两边 URL 才会一致。
- `source/images/c-ds/<slug>/`：文章截图，正文里用根绝对路径 `/images/c-ds/<slug>/xx.png`。
- `source/c-ds/<slug>/`：可编译的 C 源文件 + `run.sh`，正文末尾链接过去，读者能直接下载复现。
- `source/robots.txt`、`source/CNAME`、`source/ads.txt`：静态直出，publish.yml 会校验后两个。
- `_config.yml`（站点公共）、`_config.en.yml`（英文）、`_config.zh.yml`（中文，`root: /zh/`，输出到 `public_zh`）。
