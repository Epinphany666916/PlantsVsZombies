# 植物大战僵尸（C 版）图片资源清单与 AI 提示词

> 下面列出游戏里用到的**所有图片**。把它们用 AI 画图工具生成后，
> 按文件名保存到游戏目录下的 `assets/` 文件夹即可被程序加载。
> （没有图片也能玩——程序会自动用彩色方块占位。）
>
> **通用风格前缀（建议每个提示词都带上，保证画面统一）：**
> `Cartoon game sprite, flat vector art style like Plants vs Zombies, bold black outlines, vibrant colors, centered character, isolated on plain white background, transparent PNG, no shadow, clean composition`
>
> 尺寸建议：植物/僵尸约 100×110，子弹/阳光约 45×45，背景 900×600。
> 大多数 AI 工具（Midjourney / DALL·E / Stable Diffusion / 即梦 / 通义万相）都吃英文提示词；
> 中文工具也可直接把“说明”当中文提示词使用。

---

## 一、必需要素（缺了游戏也能跑，但建议都做）

| # | 文件名 | 中文名 | 用途 | 建议尺寸 |
|---|--------|--------|------|----------|
| 1 | `background.png` | 草坪背景 | 整个草坪底图（含 9×5 网格） | 900×600 |
| 2 | `sunflower.png` | 向日葵 | 植物：产阳光 | 100×110 |
| 3 | `peashooter.png` | 豌豆射手 | 植物：发射豌豆 | 100×110 |
| 4 | `wallnut.png` | 坚果墙 | 植物：阻挡僵尸 | 100×110 |
| 5 | `zombie.png` | 普通僵尸 | 敌人 | 100×120 |
| 6 | `conehead.png` | 路障僵尸 | 敌人（头戴路障，更耐打） | 100×120 |
| 7 | `buckethead.png` | 铁桶僵尸 | 敌人（头戴铁桶，最耐打） | 100×120 |
| 8 | `pea.png` | 豌豆子弹 | 豌豆射手射出的子弹 | 45×45 |
| 9 | `sun.png` | 阳光 | 收集用的货币 | 45×45 |
| 10 | `lawnmower.png` | 割草机 | 每行最左边的保命机关 | 60×60 |

---

### 1. background.png — 草坪背景
**说明**：俯视视角的整齐草坪，划分成 9 列 × 5 行的方格，浅绿深绿交替条纹，干净明亮，无角色。
**英文提示词**：
> Top-down view of a neatly trimmed green grass lawn divided into a 9 by 5 grid of squares, alternating light and dark green stripes, soft soil texture, flat clean game background art style, bright, no characters, no objects, simple

### 2. sunflower.png — 向日葵
**说明**：可爱的向日葵角色，黄色花瓣围绕棕色花心，花心有开心的大眼睛和笑脸，绿色茎叶。
**英文提示词**：
> Cute sunflower character plant, yellow petals around a brown-orange center face with big happy eyes and a smile, green stem and leaves, cartoon game sprite, flat vector, bold black outline, vibrant colors, centered, white background, transparent PNG

### 3. peashooter.png — 豌豆射手
**说明**：绿色豌豆射手，圆头带一张会吐豌豆的嘴，大眼睛，绿色茎。
**英文提示词**：
> Cute green peashooter plant character, a green stalk with a round head and a mouth that shoots peas, big friendly eyes, cartoon game sprite, flat vector, bold black outline, vibrant green colors, centered, white background, transparent PNG

### 4. wallnut.png — 坚果墙
**说明**：棕色椭圆坚果，简单呆萌的脸（两只眼睛、小嘴）。
**英文提示词**：
> Walnut character, a brown oval nut with a simple cute face (two eyes, small mouth), cartoon game sprite, flat shading, bold black outline, centered, white background, transparent PNG

### 5. zombie.png — 普通僵尸
**说明**：经典僵尸，灰绿色皮肤，破烂衣服，双臂前伸，表情呆滞，全身。
**英文提示词**：
> Classic cartoon zombie, grayish-green skin, tattered clothes, arms stretched forward, vacant expression, full body, cartoon game sprite, flat vector, bold black outline, centered, white background, transparent PNG

### 6. conehead.png — 路障僵尸
**说明**：僵尸头顶橙色交通路障，其余同普通僵尸。
**英文提示词**：
> Cartoon zombie wearing an orange traffic cone on its head, grayish-green skin, tattered clothes, arms forward, cartoon game sprite, flat vector, bold black outline, centered, white background, transparent PNG

### 7. buckethead.png — 铁桶僵尸
**说明**：僵尸头顶金属铁桶，其余同普通僵尸。
**英文提示词**：
> Cartoon zombie wearing a metal bucket on its head, grayish-green skin, tattered clothes, arms forward, cartoon game sprite, flat vector, bold black outline, centered, white background, transparent PNG

### 8. pea.png — 豌豆子弹
**说明**：一颗小绿色豌豆弹，圆润带一点高光。
**英文提示词**：
> A single small green pea projectile, round bright green sphere with slight shine, cartoon game icon, flat vector, bold black outline, centered, white background, transparent PNG, small

### 9. sun.png — 阳光
**说明**：发光的黄色太阳，带笑脸和光芒，橙黄配色。
**英文提示词**：
> Glowing yellow sun with a smiling face and rays around it, bright yellow and orange, cartoon game icon, flat vector, bold black outline, centered, white background, transparent PNG

### 10. lawnmower.png — 割草机
**说明**：红色小割草机，侧视图，简洁设计。
**英文提示词**：
> Small red lawn mower, side view, simple clean design, cartoon game sprite, flat vector, bold black outline, centered, white background, transparent PNG

---

## 二、可选增强（不做也不影响玩法）

| # | 文件名 | 中文名 | 说明 |
|---|--------|--------|------|
| 11 | `shovel.png` | 铲子 | 用于“铲除植物”按钮图标。当前代码用**右键**直接铲除，无需图片；想做漂亮按钮可加。 |
| 12 | 植物/僵尸**动画帧** | 行走/待机帧 | 当前用单张图。想让僵尸走路、植物摇摆，可生成 2~4 张帧图（如 `zombie_1.png`…），再扩展代码播放。 |

> 提示：游戏里的“种子卡片”（顶部那排可点击的格子）是**代码自动用植物贴图 + 文字画的**，
> 不需要单独做种子图片；阳光计数器、工具栏背景也是代码绘制。

---

## 三、使用步骤
1. 新建 `assets/` 文件夹（与 `main.c` / 生成的 `pvz` 可执行文件同级）。
2. 按上面文件名，用 AI 工具生成并导出为 **PNG（带透明背景）**。
3. 重新运行游戏，贴图即生效。
4. 想换风格？把通用风格前缀改成你喜欢的画风即可，全部资源统一改。
