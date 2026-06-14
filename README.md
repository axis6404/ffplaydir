# ffplaydir

右クリックからフォルダ内の動画をffplayでalphanumeric順（数字とか自然にした順番）に連続再生するツール。

📌 **Language / 言語**
- [🇯🇵 日本語説明 (Japanese)](#-日本語説明-japanese)
- [🇺🇸 English Description](#-english-description)

---

## 🇯🇵 日本語説明 (Japanese)

### ⚙️ 必要環境
動作には以下のパッケージが必要です。ビルド・実行の前にインストールしてください。
- `libx11-dev` (コンパイル用)
- `ffmpeg` (`ffplay`)
- `xtrace`

```bash
# Ubuntu / Debian / Linux Mint での導入例
sudo apt update
sudo apt install build-essential libx11-dev ffmpeg xtrace
```

### 🚀 インストール方法
デフォルトで `~/.local/bin` に入るため、**sudo（管理者権限）は不要**です。

```bash
git clone https://github.com
cd ffplaydir
make
make install
```
*※ `~/.local/bin` にパスが通っていることを確認してください。*

#### 🗑️ アンインストール
```bash
make uninstall
```

### ⌨️ 操作方法
動画再生中のキーボード操作です。

- **`n`** : 次の動画へ
- **`b`** : 前の動画へ
- **`q`** / **`Esc`** / **閉じるボタン** : 終了

### 📌 詳細機能・特徴
- **フォルダ・単体ファイル両対応**: 動画やフォルダを右クリックし、コンテキストメニューから「ffplay連続再生」を選択すると再生が始まります。リストの途中の動画を選んだ場合は、その位置から連続再生が開始されます。
- **シームレスな位置引き継ぎ**: 次の動画に切り替わる瞬間に、ウィンドウの表示位置（座標）とサイズがそのまま引き継がれます。
- **対応環境**: X11環境下の pcmanfm-qt または KDE6 (Dolphin/Krusaderなど) で動作します。**※Wayland環境では動作しません。**

#### 🤝 謝辞
- **Google Gemini**: このプロジェクトは、AIアシスタントとしてGoogle Geminiの協力を得て開発されました。

---

## 🇺🇸 English Description

A lightweight tool for X11 to continuously play videos in a folder using ffplay in alphanumeric order.

### ⚙️ Dependencies
The following packages are required before installation:
- `libx11-dev` (for compilation)
- `ffmpeg` (`ffplay`)
- `xtrace`

```bash
# Example for Ubuntu / Debian / Linux Mint
sudo apt update
sudo apt install build-essential libx11-dev ffmpeg xtrace
```

### 🚀 Installation
No `sudo` required. Installed to `~/.local/bin` by default.

```bash
git clone https://github.com
cd ffplaydir
make
make install
```
*Note: Make sure `~/.local/bin` is in your PATH.*

#### 🗑️ Uninstall
```bash
make uninstall
```

### ⌨️ Controls
Controls during playback:

- **`n`** : Next video
- **`b`** : Previous video
- **`q`** / **`Esc`** / **Close Button** : Exit

### 📌 Features
- **File & Folder Support**: Right-click a video or folder and select "ffplay連続再生" from the context menu to start playback. Choosing a specific file in the middle of a list starts the playlist from that file.
- **Window State Retention**: Perfectly preserves window coordinates and dimensions across file transitions.
- **Environment**: Works on X11 with pcmanfm-qt or KDE6 (Dolphin, Krusader, etc.). ***Note: Does not work on Wayland.***

#### 🤝 Acknowledgments
- **Google Gemini**: Developed with the assistance of Google Gemini AI.
