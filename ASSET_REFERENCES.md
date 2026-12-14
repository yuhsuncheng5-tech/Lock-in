# 素材來源紀錄

此文件記錄目前遊戲使用或準備測試的第三方圖片素材。加入新素材時，請記錄作者、來源、授權、用途及是否可以放入公開 repository；免費下載不代表可以重新散布素材檔案。

## 目前使用

### 史萊姆：Slime1

- 素材：[Free Slime Mobs Pixel Art Top-Down Sprite Pack](https://craftpix.net/freebies/free-slime-mobs-pixel-art-top-down-sprite-pack/)
- 來源：CraftPix.net
- 用途：一般敵人的四方向移動、受傷與攻擊動畫；程式亦載入待機圖。
- 本機位置：`assets/third_party/craftpix_slimes/PNG/Slime1/With_shadow/`
- 授權：[CraftPix 免費素材條款](https://craftpix.net/file-licenses/)；請查閱免費素材條款與重新散布限制。
- Git：素材資料夾已由 `.gitignore` 排除，不包含在目前 commit 中。其他組員需要自行取得素材並放到相同位置。

### 課程範本暫用角色圖片

- 來源：專案內 `CSI2P2-Final-Project-Template/assets/image/monster/`，參考 [課程範本 repository](https://github.com/lightbulb12294/CSI2P2-Final-Project-Template)。
- 用途：`WolfKnight` 暫時用於坦克怪；`CaveMan` 作為一般怪缺少史萊姆圖片時的備用；`Wolf` 用於快速怪及衝刺怪（衝刺怪另外顯示橘色標記）；`DemonNinja` 用於 Boss。
- 原始美術作者與素材授權：尚未確認；課程範本包含圖片本身不代表可自由公開重新散布，使用及提交前應查明來源與授權。
- 狀態：這些是測試用外觀，之後可替換；若範本素材不存在，程式會退回幾何圖形。

### Cyberpunk 主角：Biker

- 素材：[Free 3 Cyberpunk Characters Pixel Art](https://craftpix.net/freebies/free-3-cyberpunk-characters-pixel-art/)
- [CraftPix 下載頁](https://craftpix.net/download/26204/)
- 授權：[CraftPix 免費素材條款](https://craftpix.net/file-licenses/)；下載及散布前請確認當前條款。
- 用途：主角的待機與移動動畫。素材為側視角，以水平翻轉支援左右，上下移動沿用最近一次的左右朝向，並非真正四方向動畫。
- 本機位置：`assets/third_party/craftpix_cyberpunk/1 Biker/`；素材資料夾已由 `.gitignore` 排除，其他組員需自行取得並放到相同位置。

## 原創程式繪製的畫面

節拍圓圈、攻擊預警圈、黃色投射物與其粒子／漣漪目前由遊戲程式以 Allegro 幾何繪圖產生，並非已下載的第三方特效素材。
