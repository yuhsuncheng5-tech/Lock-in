# 圖片素材與授權

目前遊戲的角色與敵人圖片放在 `assets/cc0/`，可隨本專案的原始碼一起分享。下列素材發布頁均標示 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)，我們仍保留作者與來源連結以表達感謝。

| 素材 | 作者 | 用途 | 來源 |
| --- | --- | --- | --- |
| Hand-Drawn Square Characters Animated 8 Directions Top Down | rgsdev | 主角、骷髏敵人及其他敵人的動畫影格 | [OpenGameArt 素材頁](https://opengameart.org/content/hand-drawn-square-characters-animated-8-directions-top-down-free-cc0) |
| 16x16 Animated Slimes | stealthix | 一般敵人史萊姆的四方向移動 | [OpenGameArt 素材頁](https://opengameart.org/content/16x16-animated-slimes) |

主角與其他敵人使用來源包中的方向動畫；左右以水平翻轉處理。史萊姆素材只有移動影格，受傷顏色、攻擊預警與動作位移由遊戲程式產生，並非素材包原生的受傷或攻擊影格。綠色衝擊波、節拍圓圈、黃色投射物與粒子也由 Allegro 繪製。

遠程敵人（RANGED）的紫晶砲台由本專案在 [enemies/Enemy.cpp](enemies/Enemy.cpp) 使用 Allegro 即時繪製。旋轉晶片、追蹤玩家的眼睛和蓄力動畫均未使用第三方圖片，可隨專案程式碼一同公開。

大型衝刺骷髏使用上述 rgsdev 素材的 `Skeleton/idle_down_right` 四幀呈現側臉，向左時水平翻轉。史萊姆圖集從上到下依序為下、右、上、左。

## 音樂

- [Singularity](https://opengameart.org/content/singularity-0)，作者 vitalezzz，素材頁標示 CC0。
- `assets/audio/singularity_calm.ogg`：主選單、設定、Credits 與結算畫面。
- `assets/audio/singularity_action.ogg`：戰鬥畫面。暫停與升級選單時暫停，繼續遊戲時接續播放。
- 上述 OGG 由素材頁提供的 MP3 轉換，以支援 WSL 上的 Allegro 串流播放。

## 先前測試素材（不再由程式使用）

本機可能仍保留 CraftPix 史萊姆、Cyberpunk 主角及課程 template 圖片。這些不是本版所需素材；先前保留的 CraftPix 資料夾仍被 `.gitignore` 排除，不隨本專案公開散布。
