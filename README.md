# tejindrabk5 站点源码

- 线上地址：<https://tejindrabk5.github.io/>（英文，默认）、<https://tejindrabk5.github.io/zh/>（中文）
- 仓库地址：<https://github.com/tejindrabk5/tejindrabk5.github.io>
- 上游工作区：`Ganxy03/Hexo-Blogs` 的 `nodes/tejindrabk5`

**本仓库 `main` 只放源码。** `gh-pages` 分支是 Actions 自动生成的编译产物，不要手改，下次构建会被覆盖。

## 目录结构

```
_config.yml            站点基础配置（标题、作者、url、主题）
_config.en.yml         英文站构建覆盖（ignore 中文文章）
_config.zh.yml         中文站构建覆盖（/zh/ 路径，输出到 public_zh）
source/_posts/en/      英文文章（默认语言）
source/_posts/zh/      中文文章
source/CNAME           自定义域名（可选，本节点暂未绑定）
source/ads.txt         AdSense 授权文件（可选，未开通则没有）
themes/fluid/          当前启用的主题
.github/workflows/     构建发布流程
package.json           依赖清单
```

## 双语言怎么工作的

站点构建两次：英文出到根路径 `/`，中文出到 `/zh/`，页面右下角有 **EN / 中文** 切换。

两种语言的文章**按目录隔离**，互不串场：

| 目录 | 出现在 |
|---|---|
| `source/_posts/en/` | 英文站 `/` |
| `source/_posts/zh/` | 中文站 `/zh/` |

`permalink` 用的是 `:name`（文件名），所以同名的中英文文章会自动得到同一个 URL 路径，切换按钮正好能配对。

## 拉下来就能用

需要 Node.js 20+、Git。

```bash
git clone https://github.com/tejindrabk5/tejindrabk5.github.io.git
cd tejindrabk5.github.io
npm ci                    # 按 package-lock.json 精确安装，别用 npm install
npx hexo server           # 预览英文站 http://localhost:4000/
npx hexo server --config _config.yml,_config.zh.yml   # 预览中文站
```

## 怎么更新

1. **拉最新**

   ```bash
   git pull
   ```

2. **写文章**

   ```bash
   npx hexo new "My New Post"          # 生成在 source/_posts/
   ```

   把它移到 `source/_posts/en/`（英文）或 `source/_posts/zh/`（中文）。
   中文版建议和英文版**同名**，这样两者 URL 一致，切换按钮不会 404。

3. **本地看效果**

   ```bash
   npm run build:en      # 英文，输出 public/
   npm run build:zh      # 中文，输出 public_zh/
   ```

4. **推送**

   ```bash
   git add -A && git commit -m "post: my new post" && git push
   ```

   推上去后 GitHub Actions 会重新构建并更新 `gh-pages`，一两分钟生效。

## 不要提交的东西

`node_modules/`、`public/`、`public_zh/`、`db.json`、`_multiconfig.yml` 都已在 `.gitignore` 里。`public/` 是产物，提交上去会和 CI 打架。

## 和上游工作区的关系

本仓库内容由 `Ganxy03/Hexo-Blogs` 的 `nodes/tejindrabk5` 单向同步过来（`git subtree split` 后强推）。
在工作区里改、推工作区 = 覆盖本仓库 `main`；直接在本仓库改，下次工作区同步会被覆盖。二选一，别两边同时改。
