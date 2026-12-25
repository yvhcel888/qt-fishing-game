# qt-fishing-game

基于 **Qt 6 + MySQL** 的钓鱼养成游戏（C++ 课程设计）。第一人称垂钓 + 鱼缸养成：注册登录后挑选鱼塘垂钓，钓到的鱼可以放进鱼缸观赏，也可以卖出换金币、升级鱼竿。

![主菜单](docs/screenshots/main.png)

## 功能特性

- **账号系统**：注册 / 登录 / 修改密码，密码 MD5 存储，游戏昵称设置
- **四个主题鱼塘**：晨露池塘、雾隐湖、珊瑚海湾、星渊海沟，每个鱼塘栖息 3 种鱼
- **完整钓鱼流程**：甩竿 → 等待咬钩 → 张力充能 → 抛竿落水 → 遛鱼 → 上鱼结算，全程音效反馈
- **鱼缸养成**：钓到的鱼放入鱼缸游动观赏（GIF 动图），可捞出 / 卖出
- **鱼竿商店**：竹制 / 碳素 / 翡翠 / 紫金神竿 4 档，购买与装备
- **数据全部落库**：玩家、鱼塘、鱼种、鱼竿、背包鱼、已购鱼竿共 6 张表

| 登录 | 鱼塘选择 | 上鱼结算 |
|---|---|---|
| ![登录](docs/screenshots/login.png) | ![鱼塘选择](docs/screenshots/ponds.png) | ![上鱼](docs/screenshots/fishing_result.png) |

| 鱼缸 | 鱼竿商店 |
|---|---|
| ![鱼缸](docs/screenshots/tank.png) | ![商店](docs/screenshots/store.png) |

## 目录结构

```
.
├─ fg/                    # Qt 工程（Visual Studio 解决方案）
│  ├─ fg.sln
│  ├─ deploy.bat          # 构建后将 Qt DLL 部署到 exe 旁边
│  └─ fg/                 # 源码
│     ├─ main.cpp         # 入口
│     ├─ ui/              # 登录注册 / 主菜单 / 选塘 / 钓鱼 / 鱼缸 / 商店 / 主题
│     ├─ sql/             # MySQL 访问层（账号、金币、鱼竿、鱼、鱼缸）
│     ├─ md5/             # MD5 实现
│     ├─ assets/          # 游戏素材（含素材清单与授权说明 README.md）
│     └─ moc_gen.ps1      # 预构建事件：自动扫描 Q_OBJECT 头文件生成 moc
├─ sql/
│  └─ fishing_game.sql    # 建库建表 + 种子数据（一键导入）
├─ ER图/                   # 数据库 ER 图（含属性版 / 中文注释版）
├─ third_party/           # MySQL Connector C 6.1.11（仅 include / lib）
└─ docs/screenshots/      # 运行截图
```

## 环境要求

- Windows 10/11，Visual Studio 2022（MSVC v143 工具集，C++17）
- [Qt 6.8.3](https://www.qt.io/download-qt-installer)（msvc2022_64 套件），默认安装在 `D:\Qt\6.8.3\msvc2022_64`
  - 若安装路径不同，需同步修改 `fg/fg/fg.vcxproj` 中的 `<QtDir>`、`fg/fg/fg.vcxproj.user` 与 `fg/deploy.bat` 中的 `QTDIR`
- MySQL 5.7+ / 8.0（本地服务，3306 端口）
- MySQL Connector C 已内置在 `third_party/`，无需额外安装

## 快速开始

**1. 导入数据库**

```sql
-- 用 root 执行，脚本自动建库 fishing_game（utf8mb4）
source sql/fishing_game.sql
```

内置测试账号：`test` / `123456`

**2. 配置数据库连接**

连接参数在 [fg/fg/sql/sql.cpp](fg/fg/sql/sql.cpp) 的 `connect()` 中，默认连接 `127.0.0.1:3306`，账号 `root`、密码 `123456`——请按本机 MySQL 实际情况修改后再编译。

**3. 编译运行**

1. 用 VS2022 打开 `fg/fg.sln`
2. 选择 `Release | x64` 配置，直接生成（预构建事件会自动跑 moc）
3. 运行 `fg/deploy.bat`，把 Qt 运行库和 `libmysql.dll` 部署到 exe 旁边
4. 双击 `fg/x64/Release/fg.exe` 开玩

## 数据库设计

6 张表：`user`(玩家) / `pond`(鱼塘) / `fish_def`(鱼种) / `rod`(鱼竿) / `fish`(钓获的鱼) / `user_rod`(拥有的鱼竿)，关系与字段详见 [sql/fishing_game.sql](sql/fishing_game.sql) 与 [ER图/](ER图/)：

![ER 图（含属性）](ER图/ER图_fishing_game_含属性.png)

## 素材与授权

- 游戏素材以 **CC0 / CC-BY / OGA-BY / FreePixel** 免费可商用素材为主，6 张横版背景由智谱 CogView 免费模型生成
- 完整的素材清单、来源链接与署名要求见 [fg/fg/assets/README.md](fg/fg/assets/README.md)
- 代码部分以 [MIT](LICENSE) 协议开源；素材各自遵循其原始授权（其中 OGA-BY / CC-BY 素材需保留署名，见素材清单第六节）

## License

[MIT](LICENSE)
