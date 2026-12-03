TimeCodedMoviePlayer は [QMPlay2](https://github.com/zaps166/QMPlay2) をベースにした、タイムコード表示に特化した動画プレイヤーです。

## 機能
- 再生中、映像の右上に現在のフレームのタイムコード (`HH:MM:SS:FF`) を表示します
  - 29.97fps / 59.94fps はドロップフレーム表記 (`HH:MM:SS;FF`)
  - 23.976fps などはノミナルフレームレート (24fps) のノンドロップ表記
- 再生画面をクリックすると、表示中のタイムコードをクリップボードにコピーします
- メニュー「再生」から表示の切り替え (`Alt+T`) とコピー (`Ctrl+Shift+C`) も可能です

## 動作環境
- Windows 10 (64-bit) / Windows 11

## 使い方 (portable 版)
1. zip を任意のフォルダに展開します
2. `TimeCodedMoviePlayer.exe` を起動します
3. 設定は展開したフォルダ内の `settings` フォルダに保存されます (レジストリやユーザーフォルダは使用しません)

## ライセンス
QMPlay2 と同じく LGPL-3.0-or-later です。同梱の FFmpeg 等のライブラリはそれぞれのライセンスに従います。
