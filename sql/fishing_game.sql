-- ============================================================================
--  C++ 课设数据库：第一人称钓鱼 + 鱼缸养成游戏（简化版 v13）
--  库名：fishing_game        适配 MySQL 5.7+ / 8.0，字符集 utf8mb4
--  共 6 张表：user(玩家) / pond(鱼塘) / fish_def(鱼种) / rod(鱼竿) / fish(我的鱼) / user_rod(用户鱼竿)
--  v13 调整：fish_def.image 路径前面加上 assets/（相对工程运行目录 fg\fg 的完整相对路径，
--            如 assets/selected/fish/gif/chibi/8.gif），程序直接用 image 字段取图；
--            至此三条路径字段 fish_def.image / pond.bg_image / rod.icon 统一以 assets/ 开头
--  v12 调整：新增 user_rod 表记录玩家**拥有**的鱼竿（user_id/rod_id，唯一键防重复）；
--            user.rod_id 仍表示当前**装备**的鱼竿（买竿 = 往 user_rod 插一行 + 改 user.rod_id）
--  v11 调整：pond.bg_image 路径前面加上 assets/（相对工程运行目录 fg\fg 的完整相对路径，
--            如 assets/selected/background/fishpond/4.png），程序直接用 bg_image 字段即可取图
--  v10 调整：rod.icon 路径前面加上 assets/（改为相对项目根目录的完整相对路径，
--            如 assets/selected/rod/1.png），程序直接用 icon 字段即可取图
--  v9 调整：鱼竿由 5 档精简为 4 档（按精致程度编号 1→4），rod.icon 改为存选定素材路径
--           （相对 assets/ 目录）：selected/rod/1.png=竹制 / 2.png=碳素 / 3.png=翡翠 / 4.png=紫金神竿
--           （由 assets/selected/rod/四款奇幻钓鱼竿素材图.png 切分而来，透明底）
--  v8 调整：pond.bg_image 改为存“选定使用”的鱼塘背景路径（相对 assets/ 目录），
--           指向 assets/selected/background/fishpond/<编号>.png；编号与鱼塘 id 相反
--           （1.png=星渊海沟 2.png=珊瑚海湾 3.png=雾隐湖 4.png=晨露池塘），
--           已按画面场景与鱼塘介绍逐条对应
--  v7 调整：fish_def.image 改为存“选定使用”的鱼素材路径（相对 assets/ 目录），
--           指向 assets/selected/fish/gif/chibi/<编号>.gif；编号是选定 GIF 的文件名
--           （按原素材文件名字母序编号），已逐条按鱼种对应，不是按 fish_def.id 顺序
--  v6 精简说明：pond 去掉 unlock_level(解锁等级)——所有鱼塘默认全部开放；
--               rod 去掉 reel_bonus(遛鱼框宽度加成)——鱼竿不再影响钓鱼难度
--  v5 精简说明：鱼属性精简——fish_def 去掉 rarity(稀有度)、min_weight/max_weight(体重范围)，
--               base_price 改为每条鱼的固定基础售价(金币)；
--               fish 去掉 weight(体重)、satiety(饱食度)；
--               rod 去掉 rare_bonus(稀有鱼概率加成，稀有度删除后不再需要)
--  v4 精简说明：鱼种 fish_def 由 19 种精简为 12 种（4 个鱼塘 × 每塘 3 种，
--               按 4 张鱼塘背景图的场景分配栖息鱼塘）；删去草鱼、黑鱼、鳜鱼、
--               蓝吊鱼、石斑鱼、魔鬼鱼、深渊皇带鱼 7 种
--  v3 简化说明：rod 去掉 tier（档位看 id / 售价即可）；
--               user 去掉 created_at、fish 去掉 obtained_at（游戏里用不到时间）；
--               去掉手写普通索引（外键列 InnoDB 会自动建索引）；
--               去掉 SET FOREIGN_KEY_CHECKS（DROP 已按 子表 → 父表 顺序写）
--  v2 简化说明：去掉 user_rod（玩家直接 user.rod_id 装备鱼竿）；
--               fish_def 去掉 color_idx → 改为 image（品类图文件名）；
--               rod 去掉 cast_bonus/wait_reduce；fish 去掉 nickname/last_fed_at
--
--  约定：
--   1. 外键列上的 COMMENT 是「关系动词」，sql_to_ER 生成 ER 图时菱形显示：
--      装备 / 栖息于 / 钓获 / 属于 / 拥有
--   2. 密码存 32 位小写 MD5；测试账号 test / 123456
--   3. 每条鱼的售价 = fish_def.base_price（固定金币，程序直接读取）
-- ============================================================================

CREATE DATABASE IF NOT EXISTS `fishing_game`
  DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE `fishing_game`;

SET NAMES utf8mb4;

DROP TABLE IF EXISTS `fish`;
DROP TABLE IF EXISTS `fish_def`;
DROP TABLE IF EXISTS `user_rod`;
DROP TABLE IF EXISTS `user`;
DROP TABLE IF EXISTS `rod`;
DROP TABLE IF EXISTS `pond`;

-- ----------------------------------------------------------------------------
-- 1. pond 鱼塘
--    bg_image 存鱼塘背景路径（相对工程运行目录 fg\fg，以 assets/ 开头，
--    如 assets/selected/background/fishpond/4.png）；程序直接按 bg_image 字段取图
-- ----------------------------------------------------------------------------
CREATE TABLE `pond` (
  `id`           INT          NOT NULL AUTO_INCREMENT COMMENT '鱼塘编号',
  `name`         VARCHAR(50)  NOT NULL COMMENT '鱼塘名称',
  `description`  VARCHAR(200) NOT NULL DEFAULT '' COMMENT '鱼塘介绍',
  `bg_image`     VARCHAR(100) NOT NULL DEFAULT '' COMMENT '鱼塘背景图路径(以assets/开头)',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='鱼塘';

-- ----------------------------------------------------------------------------
-- 2. rod 鱼竿（4 档，按精致程度 1→4；玩家当前装备的鱼竿存在 user.rod_id）
--    icon 存鱼竿图路径（相对项目根目录，以 assets/ 开头，如 assets/selected/rod/1.png）
--    程序直接按 icon 字段取图
-- ----------------------------------------------------------------------------
CREATE TABLE `rod` (
  `id`          INT          NOT NULL AUTO_INCREMENT COMMENT '鱼竿编号',
  `name`        VARCHAR(50)  NOT NULL COMMENT '鱼竿名称',
  `price`       INT          NOT NULL DEFAULT 0 COMMENT '售价(金币)',
  `icon`        VARCHAR(100) NOT NULL DEFAULT '' COMMENT '鱼竿图标路径(以assets/开头)',
  `description` VARCHAR(200) NOT NULL DEFAULT '' COMMENT '描述',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='鱼竿';

-- ----------------------------------------------------------------------------
-- 3. user 玩家（rod_id 指向当前装备的鱼竿）
--    rod_id 上的 COMMENT '装备' 即 ER 关系动词
-- ----------------------------------------------------------------------------
CREATE TABLE `user` (
  `id`       INT         NOT NULL AUTO_INCREMENT COMMENT '玩家编号',
  `username` VARCHAR(50) NOT NULL COMMENT '用户名',
  `password` VARCHAR(64) NOT NULL COMMENT '密码(MD5)',
  `nickname` VARCHAR(50) NOT NULL DEFAULT '' COMMENT '昵称',
  `coins`    INT         NOT NULL DEFAULT 100 COMMENT '金币',
  `level`    INT         NOT NULL DEFAULT 1 COMMENT '等级',
  `rod_id`   INT         NOT NULL DEFAULT 1 COMMENT '装备',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_username` (`username`),
  CONSTRAINT `fk_user_rod` FOREIGN KEY (`rod_id`) REFERENCES `rod` (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='玩家';

-- ----------------------------------------------------------------------------
-- 4. fish_def 鱼种（图鉴）
--    image 存鱼素材路径（相对工程运行目录 fg\fg，以 assets/ 开头，
--    如 assets/selected/fish/gif/chibi/8.gif）；程序直接按 image 字段取图
--    pond_id 上的 COMMENT '栖息于' 即 ER 关系动词
-- ----------------------------------------------------------------------------
CREATE TABLE `fish_def` (
  `id`          INT          NOT NULL AUTO_INCREMENT COMMENT '鱼种编号',
  `name`        VARCHAR(50)  NOT NULL COMMENT '鱼种名称',
  `pond_id`     INT          NOT NULL COMMENT '栖息于',
  `base_price`  INT          NOT NULL DEFAULT 10 COMMENT '基础售价(金币)',
  `image`       VARCHAR(100) NOT NULL DEFAULT '' COMMENT '鱼图路径(以assets/开头)',
  `description` VARCHAR(200) NOT NULL DEFAULT '' COMMENT '图鉴描述',
  PRIMARY KEY (`id`),
  CONSTRAINT `fk_fishdef_pond` FOREIGN KEY (`pond_id`) REFERENCES `pond` (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='鱼种';

-- ----------------------------------------------------------------------------
-- 5. fish 我的鱼（钓获的鱼：in_tank=1 在鱼缸，0 在背包；可卖出删除）
--    user_id 上的 COMMENT '钓获'、fish_def_id 上的 COMMENT '属于' 即 ER 关系动词
-- ----------------------------------------------------------------------------
CREATE TABLE `fish` (
  `id`          INT          NOT NULL AUTO_INCREMENT COMMENT '鱼编号',
  `user_id`     INT          NOT NULL COMMENT '钓获',
  `fish_def_id` INT          NOT NULL COMMENT '属于',
  `in_tank`     TINYINT(1)   NOT NULL DEFAULT 1 COMMENT '1鱼缸中 0背包',
  PRIMARY KEY (`id`),
  CONSTRAINT `fk_fish_user`    FOREIGN KEY (`user_id`)     REFERENCES `user` (`id`)     ON DELETE CASCADE,
  CONSTRAINT `fk_fish_fishdef` FOREIGN KEY (`fish_def_id`) REFERENCES `fish_def` (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='我的鱼';

-- ----------------------------------------------------------------------------
-- 6. user_rod 用户鱼竿（记录玩家拥有的鱼竿；当前装备的鱼竿仍存在 user.rod_id）
--    user_id 上的 COMMENT '拥有'、rod_id 上的 COMMENT '属于' 即 ER 关系动词
--    唯一键 (user_id, rod_id) 防止同一玩家重复记录同一根鱼竿
-- ----------------------------------------------------------------------------
CREATE TABLE `user_rod` (
  `id`      INT NOT NULL AUTO_INCREMENT COMMENT '记录编号',
  `user_id` INT NOT NULL COMMENT '拥有',
  `rod_id`  INT NOT NULL COMMENT '属于',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_user_rod` (`user_id`, `rod_id`),
  CONSTRAINT `fk_userrod_user` FOREIGN KEY (`user_id`) REFERENCES `user` (`id`) ON DELETE CASCADE,
  CONSTRAINT `fk_userrod_rod`  FOREIGN KEY (`rod_id`)  REFERENCES `rod` (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='用户鱼竿';

-- ============================================================================
-- 初始数据
-- ============================================================================

-- 鱼竿（4 档，按精致程度 1→4；icon 为相对项目根目录的路径，指向 selected/rod/ 下切分好的鱼竿图）-
--   1.png 竹制（最朴素） / 2.png 碳素（黑色碳素+绕线轮） / 3.png 翡翠（碧绿竿身+银藤饰）
--   4.png 紫金神竿（红金竿身+紫色灵珠+金龙，最华丽）
INSERT INTO `rod` (`id`, `name`, `price`, `icon`, `description`) VALUES
(1, '竹制鱼竿',     0, 'assets/selected/rod/1.png', '村口老师傅削的竹竿，陪伴每一位新手。'),
(2, '碳素鱼竿',  1000, 'assets/selected/rod/2.png', '轻若无物，敏锐手感。'),
(3, '翡翠鱼竿',  3500, 'assets/selected/rod/3.png', '碧玉为身、银藤缠饰，流光溢彩的珍品鱼竿。'),
(4, '紫金神竿', 12000, 'assets/selected/rod/4.png', '紫金铸身、灵珠镶嵌，传说只有最顶尖的钓手才配拥有。');

-- 鱼塘（bg_image 为相对工程目录的路径，指向 assets/selected/background/fishpond/ 下选定的背景，编号与鱼塘 id 相反）-
INSERT INTO `pond` (`id`, `name`, `description`, `bg_image`) VALUES
(1, '晨露池塘', '村口的小池塘，晨光洒在水面上，适合新手练手。', 'assets/selected/background/fishpond/4.png'),
(2, '雾隐湖',   '终年薄雾缭绕的静谧湖泊，传说有灵鱼出没。',       'assets/selected/background/fishpond/3.png'),
(3, '珊瑚海湾', '碧蓝的浅海珊瑚礁，热带鱼成群结队。',             'assets/selected/background/fishpond/2.png'),
(4, '星渊海沟', '星夜下泛着荧光的深渊海沟，只属于最顶尖的钓手。', 'assets/selected/background/fishpond/1.png');

-- 鱼种（12 种：每个鱼塘 3 种，image 为相对工程目录的完整路径，指向 assets/selected/fish/gif/chibi/ 下选定的 GIF）-
-- image 对应关系（按原素材名逐条核对，GIF 编号≠鱼种 id）：
--   assets/selected/fish/gif/chibi/8.gif=鲫鱼(原goldfish)  4.gif=鲤鱼(carp)      9.gif=锦鲤(koi)
--   2.gif=鲈鱼(bass)             12.gif=银月鲟(sturgeon) 7.gif=湖心圣鲤(golden/bonefish)
--   5.gif=小丑鱼(clownfish)     11.gif=狮子鱼(lionfish)  3.gif=海神金枪鱼(bluefin-tuna)
--   10.gif=灯笼鱼(lanternfish)  6.gif=星鳗(eel)          1.gif=星辉海龙(arowana)
-- 分塘依据 assets/selected/background/fishpond/ 的 4 张选定背景图（编号与鱼塘 id 相反）：
--   fishpond/4.png  晨露池塘(id 1)：晨光池塘（芦苇、睡莲、木栈桥）→ 淡水池塘鱼
--   fishpond/3.png  雾隐湖(id 2)  ：圆月夜薄雾针叶林湖           → 湖鱼 + 月夜传说鱼
--   fishpond/2.png  珊瑚海湾(id 3)：晴天椰林沙滩、浅海珊瑚礁     → 热带礁鱼
--   fishpond/1.png  星渊海沟(id 4)：星空下荧光蓝紫夜湖           → 发光深海鱼 + 星辰传说鱼
INSERT INTO `fish_def` (`id`, `name`, `pond_id`, `base_price`, `image`, `description`) VALUES
-- 晨露池塘
( 1, '鲫鱼',       1,   12, 'assets/selected/fish/gif/chibi/8.gif',  '池塘里最常见的小鱼，性子温和。'),
( 2, '鲤鱼',       1,   16, 'assets/selected/fish/gif/chibi/4.gif',  '金橙色的鳞片在阳光下很显眼。'),
( 3, '锦鲤',       1,   80, 'assets/selected/fish/gif/chibi/9.gif',  '据说钓到它的人一整天都会有好运。'),
-- 雾隐湖
( 4, '鲈鱼',       2,   40, 'assets/selected/fish/gif/chibi/2.gif',  '肉质鲜美，是钓客们的老朋友。'),
( 5, '银月鲟',     2,  260, 'assets/selected/fish/gif/chibi/12.gif', '只在月圆之夜浮上湖面的古老鱼种。'),
( 6, '湖心圣鲤',   2,  900, 'assets/selected/fish/gif/chibi/7.gif',  '传说守护着雾隐湖的灵鱼，通体泛着圣光。'),
-- 珊瑚海湾
( 7, '小丑鱼',     3,   50, 'assets/selected/fish/gif/chibi/5.gif',  '在海葵间钻来钻去的小可爱。'),
( 8, '狮子鱼',     3,  300, 'assets/selected/fish/gif/chibi/11.gif', '华丽的长鳍如同展开的羽扇，美丽却危险。'),
( 9, '海神金枪鱼', 3, 1200, 'assets/selected/fish/gif/chibi/3.gif',  '海洋中的银色闪电，只有最强的钓手才能征服。'),
-- 星渊海沟
(10, '灯笼鱼',     4,  140, 'assets/selected/fish/gif/chibi/10.gif', '头顶挂着一盏小灯，在黑暗中幽幽发亮。'),
(11, '星鳗',       4,  480, 'assets/selected/fish/gif/chibi/6.gif',  '身上布满星点斑纹，夜色中若隐若现。'),
(12, '星辉海龙',   4, 2600, 'assets/selected/fish/gif/chibi/1.gif',  '坠入深海的星辰所化，鳞片流淌着星光。');

-- 测试账号：test / 123456（MD5 = e10adc3949ba59abbe56e057f20f883e），装备竹制鱼竿
INSERT INTO `user` (`id`, `username`, `password`, `nickname`, `coins`, `level`, `rod_id`) VALUES
(1, 'test', 'e10adc3949ba59abbe56e057f20f883e', '测试玩家', 500, 3, 1);

-- 测试玩家有两条鱼：一条在鱼缸，一条在背包
INSERT INTO `fish` (`id`, `user_id`, `fish_def_id`, `in_tank`) VALUES
(1, 1, 1, 1),
(2, 1, 3, 0);

-- 测试玩家拥有的鱼竿：初始拥有当前装备的竹制鱼竿（rod_id=1）
INSERT INTO `user_rod` (`id`, `user_id`, `rod_id`) VALUES
(1, 1, 1);
