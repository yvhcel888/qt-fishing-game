# fishing_game 素材清单与使用说明

> 网上免费可商用素材为主（CC0 / CC-BY / OGA-BY / FreePixel License）；
> 仅 6 张横版 16:9 背景是智谱免费生图模型（CogView-3-Flash）生成。
> 更新：2026-12-19（增加 85 种品类鱼 + 全部透明底 GIF 动图）

## 一、目录结构

```
assets/
├─ selected/                         ★选定使用的素材（数据库直接引用这里，路径相对 assets/）
│  ├─ fish/gif/chibi/1~12.gif        选定的 12 种鱼游动 GIF（编号按原素材字母序，≠鱼种 id；对应见 §三）
│  ├─ fish/creatures/ + golden/      选定鱼种的静态 PNG（与 fish/creatures/ 同名同图）
│  ├─ rod/1~4.png                    选定的 4 根鱼竿（按精致程度：1 竹制、2 碳素、3 翡翠、4 紫金神竿）
│  ├─ 四款奇幻钓鱼竿素材图.png        鱼竿源拼图（1448×1086 透明底，保留备查）
│  └─ background/
│     ├─ fishpond/1~4.png            选定的 4 张鱼塘背景（800×600；编号与鱼塘 id 相反，见 §五）
│     ├─ fishbowl/fishbowl.png       选定的鱼缸背景（400×300）
│     └─ 四季幻境池塘拼图.png         4 张鱼塘背景的 2×2 拼图（预览用，不入库）
├─ fish/
│  ├─ creatures/                     ★品类鱼：83 种不同鱼形（200×200 透明 PNG）+ golden/ 2 张金色传说鱼
│  │   albacore-chibi.png、anglerfish-chibi.png、clownfish-chibi.png、carp-chibi.png、
│  │   koi-chibi.png、sturgeon-chibi.png、manta-ray-chibi.png、oarfish-chibi.png …
│  ├─ gif/
│  │  ├─ chibi/                      ★透明底游动 GIF：85 个（83 种 + golden_ 2 个），10 帧摆尾+浮动
│  │  └─ sheet/                      ★透明底逐帧 GIF：48 个 = 12 配色 × 4 动作(idle/swim/eat/win)
│  ├─ fish_sprite_sheet_64.png       精灵表（1 种鱼形 × 12 配色 × 8 动作 × 4 帧，透明底）
│  ├─ fish_sprite_sheet_32.png       同上，32px 帧版
│  ├─ fish_gif_256.gif               官方预览动图
│  ├─ fish_full.png / fish2.png / fish3.png   （Swimming Fish 帧序列，透明底）
│  └─ goldfish/Goldfish/             矢量金鱼（身体/尾/鳍/眼分离 + all.png，透明底）
├─ background/
│  ├─ ai/                            ★横版 1440×676（不透明，满屏背景用）：
│  │   pond_1_chenlu.png 晨露池塘 / pond_2_wuyin.png 雾隐湖
│  │   pond_3_shanhu.png 珊瑚海湾 / pond_4_xingyuan.png 星渊海沟
│  │   tank_bg.png 鱼缸 / title_bg.png 登录·标题页
│  ├─ legendarycatch/                备用：FreePixel 像素风景（多为竖版 224×400，含 lake_bg_1~6 等 20 张）
│  └─ freepixel/aquarium.png         200×200 透明底蓝发小鱼娘头像
├─ icon/
│  ├─ rods/rod_1.png ~ rod_5.png     ★鱼竿 5 档图标（256×256 透明底，对应 rod.icon）
│  └─ legendarycatch/                像素 UI（透明底）：6 个菜单图标(鱼市/船铺/探索/钓具箱/图鉴/锻造)、
│                                    木牌 panel、画框 ornate、箭头、天气/时间、logo
├─ rod/
│  ├─ skins/                         ★鱼竿皮肤 8 张（200×200 透明底，对应 rod.icon）：
│  │   bamboo_rod.png(竹制) / rod__simple_basic.png(玻璃钢) / rod__masterwork_quality.png(碳素)
│  │   rod__ornate_decorated.png(鎏金) / rod__enchanted_magical_glow.png(星辰神竿)
│  │   备用：rod__old_rusty_worn.png / rod__broken_damaged.png / rod__cursed_dark.png
│  └─ freepixel/oga_fishing_rod.png 64×64 像素鱼竿（透明底，第一人称竿原图）
├─ fx/oga_splash_2.png               水花 4 帧（128×32，每帧 32×32，透明底）+ splash_pack/ 备用
└─ sfx/                              音效：fisheefects / water_pack / rpg_pack / bubbles
```

## 二、★鱼的素材怎么用（3 套方案）

### 方案 A（推荐）：creatures 品类鱼 ——「不同形状、不同品类」

- `fish/creatures/*.png`：**83 种不同物种**的 Q 版像素鱼（200×200 透明底 PNG），不是同形状换色。
  例：`clownfish-chibi`(小丑鱼)、`koi-chibi`(锦鲤)、`sturgeon-chibi`(鲟鱼)、`grouper-chibi`(石斑)、
  `lionfish-chibi`(狮子鱼)、`manta-ray-chibi`(蝠鲼)、`oarfish-chibi`(皇带鱼)、`arowana-chibi`(龙鱼)、
  `bluefin-tuna-chibi`(蓝鳍金枪鱼)、`lanternfish-chibi`(灯笼鱼)、`bowfin-chibi`(黑鱼/鳢)、`bass-chibi`(鲈鱼)…
- `fish/gif/chibi/*.gif`：每个物种一张**透明底游动 GIF**（10 帧、110ms/帧、200×200，列波动摆尾 + 上下浮动）。
- 用法：
  - 图鉴/鱼卡/商店/背包：直接用 PNG（任意缩放不糊）；
  - 鱼缸/鱼塘里游动：用 GIF（`QMovie`）**或**用 PNG 在代码里做动画（水平翻转朝向 + `sin(t)` 上下浮动/轻微缩放），透明底 PNG 边缘干净、更灵活。
  - 想「朝左游」：PNG/GIF 默认朝右（部分品种朝左），用 `QPainter` 水平镜像即可。

### 方案 B：精灵表（sprite sheet，逐帧多动作）

`fish_sprite_sheet_64.png`（1024×1536，每帧 64×64，**16 列 × 24 行**）

**为什么看着“密集”？** 它是一张**图集**：一张 PNG 里按网格排了 **12 配色 × 8 动作 × 4 帧 = 384 帧**，
不是给人直接看的，是给代码「切格子」用的——每次只取 64×64 的一格来画。打开 `fish/gif/sheet/` 的
GIF 就能看到单条鱼切出来后的效果。

**网格排布**：12 种配色分成 3 个 band（每 band 8 行），每 band 里横排 4 个配色块（每块 4 列）：

| band | 行范围 | block 0 | block 1 | block 2 | block 3 |
|---|---|---|---|---|---|
| 0 | 0–7 | color_idx 0 深蓝 | 1 棕 | 2 蓝紫 | 3 洋红 |
| 1 | 8–15 | color_idx 4 紫 | 5 青 | 6 橙 | 7 黄 |
| 2 | 16–23 | color_idx 8 绿 | 9 粉 | 10 黑 | 11 红 |

每个配色块 = 4 列（4 帧循环）× 8 行（动作）：

| anim 行 | 动作 | 用途 |
|---|---|---|
| 0 | Idle 待机 | 鱼缸悬停 |
| 1 | Swim 游动 | 鱼缸/鱼塘游动主力 |
| 2 | SwimDown 下潜 | 向下游 |
| 3 | Win 胜利 | 上鱼/胜利 |
| 4 | Heal 治愈 | 恢复/喂食反馈 |
| 5 | Eat 进食/吐泡 | 喂食、咬钩 |
| 6 | Death 死亡 | 失败/被吃 |
| 7 | Attack 攻击 | 咬钩瞬间 |

**切帧公式**（`color_idx` 即 `fish_def.color_idx`，`frame` 0..3，`anim` 0..7，`F`=64 或 32）：

```
band  = color_idx / 4        （整数除）
block = color_idx % 4
x     = (block * 4 + frame) * F
y     = (band  * 8 + anim)  * F
```

例：鲫鱼 color_idx=2、游动 anim=1、第 0 帧 → `x=(2*4+0)*64=512, y=(0*8+1)*64=64`。
Qt 里用 `QPixmap::copy(x, y, F, F)` 切帧 + `QTimer` 每 80~120ms 换下一格。
`fish/gif/sheet/` 里已把 12 配色 × idle/swim/eat/win 切好成 **48 张透明底 GIF**（可直接 `QMovie` 播）。

### 方案 C：零散素材（备用）

`fish_full.png`（200×300，3 帧 200×100 斜向游动）、`fish2.png`、`fish3.png`、`goldfish/Goldfish/*`（分件矢量金鱼，可自己拼摆动）。

## 三、fish_def 12 种鱼 ↔ 鱼塘 ↔ 素材映射（数据库 `fish_def.image` 存选定素材路径，相对 `assets/`）

> 当前数据库（v13）：鱼种仍为 **12 种（每个鱼塘 3 种）**——v4 由 19 种精简而来，v5 精简鱼属性（去掉稀有度/体重/饱食度），v6 精简鱼竿/鱼塘字段；v7 把 `fish_def.image` 改为存**选定使用**的鱼素材路径（`selected/fish/gif/chibi/<编号>.gif`），v8 把 `pond.bg_image` 改为存**选定使用**的鱼塘背景路径（`selected/background/fishpond/<编号>.png`，编号与鱼塘 id 相反），v9 把鱼竿精简为 4 档（按精致程度：1 竹制→2 碳素→3 翡翠→4 紫金神竿），v10 把 `rod.icon` 改为带 `assets/` 前缀的完整相对路径 `assets/selected/rod/1~4.png`，v11 把 `pond.bg_image` 同样改为带 `assets/` 前缀的 `assets/selected/background/fishpond/1~4.png`，v12 新增 `user_rod` 表记录玩家拥有的鱼竿（`user.rod_id` 仍为当前装备），v13 把 `fish_def.image` 同样改为带 `assets/` 前缀的 `assets/selected/fish/gif/chibi/1~12.gif`（三条路径字段统一为 `assets/...` 完整相对路径，均相对工程目录 `fg\fg`，程序直接用字段取图）。按画面场景分塘：
> 晨露池塘（晨曦村口池塘）→ 淡水鱼；雾隐湖（圆月夜薄雾针叶林湖）→ 湖鱼 + 月夜传说鱼；
> 珊瑚海湾（晴天椰树沙滩、浅海珊瑚礁）→ 热带礁鱼；星渊海沟（星空下荧光蓝紫深渊）→ 发光深海鱼 + 星辰传说鱼。
> `SELECT image FROM fish_def` 拿到的就是完整相对路径（`assets/selected/fish/gif/chibi/<编号>.gif`，选定 12 个游动 GIF；编号按原素材文件名字母序，**≠ 鱼种 id**，下表已逐条对应），直接用字段取图即可。
> 选定鱼种的静态图在 `selected/fish/creatures/`（与 `fish/creatures/` 同名同图）；选定鱼缸背景在 `selected/background/fishbowl/fishbowl.png`。
> 精灵表（方案 B）仍作备用逐帧素材，已切好的 48 张透明 GIF 在 `fish/gif/sheet/`。

| id | 鱼名 | 所在鱼塘（pond_id） | `fish_def.image`（现用，`assets/` 下） | 原品类图（`fish/creatures/`） | 原 GIF（`fish/gif/chibi/`） |
|---|---|---|---|---|---|
| 1 | 鲫鱼 | 晨露池塘(1) | `selected/fish/gif/chibi/8.gif` | `goldfish-chibi.png` | `goldfish-chibi.gif` |
| 2 | 鲤鱼 | 晨露池塘(1) | `selected/fish/gif/chibi/4.gif` | `carp-chibi.png` | `carp-chibi.gif` |
| 3 | 锦鲤 | 晨露池塘(1) | `selected/fish/gif/chibi/9.gif` | `koi-chibi.png` | `koi-chibi.gif` |
| 4 | 鲈鱼 | 雾隐湖(2) | `selected/fish/gif/chibi/2.gif` | `bass-chibi.png` | `bass-chibi.gif` |
| 5 | 银月鲟 | 雾隐湖(2) | `selected/fish/gif/chibi/12.gif` | `sturgeon-chibi.png` | `sturgeon-chibi.gif` |
| 6 | 湖心圣鲤 | 雾隐湖(2) | `selected/fish/gif/chibi/7.gif` | `golden/bonefish-trophy-gold.png` | `golden_bonefish-trophy-gold.gif` |
| 7 | 小丑鱼 | 珊瑚海湾(3) | `selected/fish/gif/chibi/5.gif` | `clownfish-chibi.png` | `clownfish-chibi.gif` |
| 8 | 狮子鱼 | 珊瑚海湾(3) | `selected/fish/gif/chibi/11.gif` | `lionfish-chibi.png` | `lionfish-chibi.gif` |
| 9 | 海神金枪鱼 | 珊瑚海湾(3) | `selected/fish/gif/chibi/3.gif` | `bluefin-tuna-chibi.png` | `bluefin-tuna-chibi.gif` |
| 10 | 灯笼鱼 | 星渊海沟(4) | `selected/fish/gif/chibi/10.gif` | `lanternfish-chibi.png` | `lanternfish-chibi.gif` |
| 11 | 星鳗 | 星渊海沟(4) | `selected/fish/gif/chibi/6.gif` | `eel-chibi.png` | `eel-chibi.gif` |
| 12 | 星辉海龙 | 星渊海沟(4) | `selected/fish/gif/chibi/1.gif` | `arowana-chibi.png` | `arowana-chibi.gif` |

> 每个鱼塘 3 种鱼；v5 起鱼种不再区分稀有度（`fish_def.rarity` 已删），同一鱼塘内的鱼种等概率出现。
> 选定 GIF 按原文件名字母序编号：1=arowana、2=bass、3=bluefin-tuna、4=carp、5=clownfish、6=eel、7=golden_bonefish-trophy-gold、8=goldfish、9=koi、10=lanternfish、11=lionfish、12=sturgeon（已与 `fish/gif/chibi/` 原文件 MD5 核对一致）。
> 其余 70+ 种 chibi 鱼（含已删除的草鱼 `dace`、黑鱼 `bowfin`、鳜鱼 `perch`、蓝吊鱼 `bluefish`、石斑鱼 `grouper`、魔鬼鱼 `manta-ray`、皇带鱼 `oarfish`）素材仍在，可随时扩充鱼种；`creatures/golden/` 里的 2 张金色传说鱼已生成 `golden_*.gif`。

## 四、透明通道说明

- **透明底（RGBA PNG → Qt 里 `setPixmap`/自绘无白边）**：
  `fish/creatures/*`、`fish/goldfish/*`、`fish/fish_sprite_sheet_*.png`、`fish/fish_full|fish2|fish3.png`、
  `fish/gif/chibi/*.gif`、`fish/gif/sheet/*.gif`、`rod/skins/*`、`icon/rods/rod_*.png`、`icon/legendarycatch/*`（20 个，均为透明底）、
  `background/freepixel/aquarium.png`、`rod/freepixel/oga_fishing_rod.png`、`fx/oga_splash_2.png`、`fx/splash_pack/splash/splash.png`
- **全透明 GIF**：`gif/chibi/` 85 张 + `gif/sheet/` 48 张，`transparency` 索引已写入 GIF，Qt `QMovie` 直接透明叠加。
- **不透明（本来就该满屏）**：`background/ai/*`（6 张横版背景）、`background/legendarycatch/*`（像素风景）。
- 之前两件带底色、难看的杂项（白底 `AmateurFishingExtreme.png`、蓝底 `oga_splash_1.png`）以及 8 个自带不透明底的 XLARGE 图标**已删除**。

## 五、背景 / 图标 / 鱼竿 / 水花 / 音效

| 素材 | 位置 | 说明 |
|---|---|---|
| 4 个鱼塘背景 | `assets/selected/background/fishpond/`：`4.png`(晨露/pond 1)、`3.png`(雾隐/pond 2)、`2.png`(珊瑚海湾/pond 3)、`1.png`(星渊海沟/pond 4) | `pond.bg_image` 字段直接存这个带 `assets/` 前缀的完整相对路径（相对工程目录 `fg\fg`，直接用字段取图；**编号与鱼塘 id 相反**）；旧背景 `background/ai/pond_*.png` 备用 |
| 鱼缸背景 | `selected/background/fishbowl/fishbowl.png` | 400×300，中央留空，鱼游在这里；旧版 `background/ai/tank_bg.png` 备用 |
| 标题/登录背景 | `background/ai/title_bg.png` | 或 `legendarycatch/` 竖版像素画 |
| 鱼竿（`rod.icon`，现用） | `assets/selected/rod/1~4.png` | 数据库存带 `assets/` 前缀的完整相对路径（相对工程目录 `fg\fg`，程序直接用 `rod.icon` 取图）。选定 4 根，按精致程度命名：`1.png` 竹制（最朴素）/ `2.png` 碳素（黑碳竿+绕线轮）/ `3.png` 翡翠（碧玉竿身+银藤饰）/ `4.png` 紫金神竿（红金竿身+紫色灵珠+金龙）；透明底、原始分辨率（高约 1065px）；由 `selected/四款奇幻钓鱼竿素材图.png` 切分并去掉 alpha≤8 杂点而来 |
| 鱼竿皮肤（旧版备用） | `rod/skins/<icon>` | 8 张 200×200 透明 PNG：`bamboo_rod.png`(竹制) / `rod__simple_basic.png`(玻璃钢) / `rod__masterwork_quality.png`(碳素) / `rod__ornate_decorated.png`(鎏金) / `rod__enchanted_magical_glow.png`(星辰神竿) + 备用旧锈/断/诅咒；已被 `selected/rod/` 取代，仅作备用 |
| 鱼竿备用小图标 | `icon/rods/rod_1.png~rod_5.png` | 256×256 透明底（旧版按档位调色的小图标，可做商城小图标） |
| 鱼竿原图 | `rod/freepixel/oga_fishing_rod.png` | 64×64 像素竿（透明底），可放大镜像做第一人称竿 |
| 菜单图标 | `icon/legendarycatch/` | 鱼市/船铺/探索/钓具箱/图鉴/锻造 + 木牌/画框/箭头/天气/时间 |
| 水花 4 帧 | `fx/oga_splash_2.png` | 128×32 = 4 帧 32×32，透明底；浮漂落水/上鱼时播 |
| 音效（CC0） | `sfx/fisheefects/*.wav`、`sfx/bubbles/*.wav` | wav 用 Win32 `PlaySound` 直接播（推荐）：reel/splash/bloop/uhoh/point_special… |
| 音效（CC0 ogg 备用） | `sfx/water_pack/`（splash_01~15、bubble_*、loop_water_*）、`sfx/rpg_pack/`（item_coins_01~04、item_gem_*、spell_*） | Qt 未装 Multimedia，ogg 需额外解码器，优先用 wav |

音效映射建议：甩竿 `cursor_select.wav` / 落水 `splash.wav` 或 `water_pack/splash_*.ogg` / 咬钩 `point_special.wav` `bloop.wav` / 收线 `reel.wav` / 失败 `uhoh.wav` / 金币 `rpg_pack/item_coins_*.ogg` / 上鱼 `rpg_pack/item_gem_*.ogg`。

## 六、授权与出处

| 素材 | 作者 / 站点 | 授权 | 署名要求 | 链接 |
|---|---|---|---|---|
| Cute Fish Sprites（`fish_sprite_sheet_*.png`、`fish_gif_256.gif`） | chips8688 / OpenGameArt | **OGA-BY 3.0** | **必须署名**：`Fish sprites by chips8688 (OGA-BY 3.0)` | https://opengameart.org/content/cute-fish-sprites |
| Swimming Fish（fish_full/fish2/fish3） | You're Perfect Studio / OpenGameArt | CC0 / CC-BY 4.0 / OGA-BY 3.0 | 建议署名 | https://opengameart.org/content/swimming-fish |
| Cartoon Goldfish | overcrafted / OpenGameArt | CC0 | 不需要 | https://opengameart.org/content/cartoon-goldfish |
| **fishing-creatures 品类鱼（83 种 chibi + 2 金色鱼）** | FreePixel | FreePixel Asset License（个人/商用免费、无需署名、不可转售原文件） | 不需要 | https://freepixel.art/browse/fishing-creatures/ （单件：`https://freepixel.art/asset/fishing-creatures/<名字>-chibi/`） |
| FreePixel「Legendarycatch」钓鱼包（背景 20 张、图标/木牌/画框 20 个） | FreePixel | 同上 | 不需要 | https://freepixel.art/browse/fishing/ （单件：`https://freepixel.art/asset/fishing/<文件名去扩展名>/`） |
| aquarium.png | FreePixel | 同上 | 不需要 | https://freepixel.art/asset/kids-game/aquarium/ |
| **鱼竿皮肤 8 张（rod/skins/）** | FreePixel（runner-tools 系列） | FreePixel Asset License（同上） | 不需要 | https://freepixel.art/asset/runner-tools/fishing_rod__simple_basic/ 等 7 个页面 + https://freepixel.art/asset/farming/farming-fishing-rod-bamboo-line_20260217_040519/ |
| 像素鱼竿（oga_fishing_rod.png，5 档图标由它调色而来） | Calciumtrice 风格 / OpenGameArt | CC-BY | 需署名 | https://opengameart.org/content/fishing-pole-in-calciumtrices-style |
| 水花 4 帧（fx/oga_splash_2.png） | OpenGameArt | CC-BY | 需署名 | https://opengameart.org/content/splash-effect-32x32 |
| 水花包（fx/splash_pack/） | OpenGameArt | CC-BY-SA | 需署名，相同方式共享 | https://opengameart.org/content/water-splash |
| 40 CC0 water / splash / slime SFX（water_pack） | OpenGameArt | CC0 | 不需要 | https://opengameart.org/content/40-cc0-water-splash-slime-sfx |
| 80 CC0 RPG SFX（rpg_pack） | OpenGameArt | CC0 | 不需要 | https://opengameart.org/content/80-cc0-rpg-sfx |
| Fisheefects（reel/splash/bloop/uhoh 等 wav） | OpenGameArt | CC0 / OGA-BY | 建议署名 | https://opengameart.org/content/fisheefects |
| Bubble Sound Effects（bubbles/*.wav） | OpenGameArt | CC0 | 不需要 | https://opengameart.org/content/bubble-sound-effects |
| 6 张横版背景（pond_1~4 / tank_bg / title_bg） | **AI 生成**：智谱 BigModel `cogview-3-flash`（免费模型） | 生成内容，项目自用 | 不需要（底边角标已裁掉） | https://open.bigmodel.cn/ |

### 注意

- `icon/legendarycatch/` 里的 `logo_*`、`ornate_*` 印有英文品牌名 “Legendary Catch / Legendary Cash”，**不建议当游戏标题**；标题用 Qt 文字 + `wood_panel_large`（木牌底图）。
- OGA-BY / CC-BY 素材在报告“素材来源”里务必署名（可直接引用上表）。
- 像素风备用背景多为**竖版 224×400**；桌面横屏主界面用 `background/ai/` 的 16:9 图。

## 七、自己再生成/处理动图的方法（可选）

- 把任意连续帧改成 GIF（Python + Pillow）：
  ```python
  from PIL import Image
  frames = [Image.open(f"frame_{i}.png").convert("RGBA") for i in range(4)]
  frames[0].save("out.gif", save_all=True, append_images=frames[1:],
                 duration=120, loop=0, disposal=2)   # Pillow 会自动保留 alpha 透明
  ```
- 精灵表切帧成 GIF：按第二节公式 `crop((x, y, x+64, y+64))` 取 4 帧再按上面保存即可。
- Qt 里更推荐直接用透明 PNG + `QPainter` 代码动画（水平翻转 + 浮动/摆尾），不依赖 GIF 解码，切换朝向和速度都更自由。
