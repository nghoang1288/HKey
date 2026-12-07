# Ghi nhận

HKey là bản phái sinh cho Windows của **Vikey**, tác giả Tony Dinh (Đinh Quang Trung),
GPL-3.0. Vikey dựa trên **OpenKey** của Tuyên Mai (GPL-3.0). Engine gõ, dữ liệu từ và
bộ kiểm thử của HKey xuất phát từ Vikey.

Ứng dụng chỉ chứa số liệu thống kê từ (tần suất, cặp từ), không chứa văn bản gốc.

## Mã nguồn
- [Vikey](https://github.com/tonyminibot/Vikey), Tony Dinh (GPL-3.0): engine, ứng dụng Windows gốc
- [OpenKey](https://github.com/tuyenvm/OpenKey), Tuyên Mai (GPL-3.0)
- [TweetNaCl](https://tweetnacl.cr.yp.to), Daniel J. Bernstein và cộng sự (public domain): đi kèm trong `Windows/App/third_party/`, dự kiến dùng cho kiểm chữ ký Ed25519 của bản cập nhật từ bản 1.3.0
- [Inno Setup](https://jrsoftware.org/isinfo.php), Jordan Russell, Martijn Laan (Inno Setup License): trình cài đặt Windows

## Dữ liệu từ (đếm vào ứng dụng)
Chỉ có số liệu tần suất từ và cặp từ được đưa vào ứng dụng.

- [FrequencyWords (OpenSubtitles 2018)](https://github.com/hermitdave/FrequencyWords), Hermit Dave (CC BY-SA 4.0)
- [FineWeb-2 and FineWeb](https://huggingface.co/datasets/HuggingFaceFW/fineweb-2), Hugging Face (ODC-By 1.0)
- [HPLT v2](https://hplt-project.org), High Performance Language Technologies (CC0)
- [MADLAD-400](https://huggingface.co/datasets/allenai/MADLAD-400), Google (ODC-By 1.0)
- [Reddit comments](https://huggingface.co/datasets/tensorshield/reddit_dataset_157), tensorshield/reddit_dataset_157 (MIT)
- [Vietnamese forums and reader comments](https://vikey.app/acknowledgements), VnExpress, Tuổi Trẻ, Tinhte, Otofun, Dạy Nhau Học (word statistics)
- [Emoji names and keywords (CLDR)](https://cldr.unicode.org), Unicode, Inc. (Unicode License v3)
- [Emojibase](https://emojibase.dev), Miles Johnson (MIT)

## Dữ liệu kiểm thử (không nằm trong ứng dụng)
Chỉ dùng để đo và tinh chỉnh độ chính xác.

- [ViLexNorm](https://github.com/ngxtnhi/ViLexNorm), Nguyen et al., EACL 2024 (CC BY-NC-SA 4.0)
- [UIT-ViCTSD](https://huggingface.co/datasets/tarudesu/ViCTSD), UIT NLP Group (research use)
- [VietMix](https://huggingface.co/datasets/razent/vietmix), EACL 2026 (research use)
- [Tap typing with touch sensing images](https://github.com/google-research-datasets/tap-typing-with-touch-sensing-images), Google Research (CC BY 4.0)
- [How We Type: Mobile](https://userinterfaces.aalto.fi/how-we-type-mobile), Aalto University (research use)
- [GitHub Typo Corpus](https://github.com/mhagiwara/github-typo-corpus), Hagiwara & Mita, LREC 2020 (research use)
- [Birkbeck spelling error corpus](https://www.dcs.bbk.ac.uk/~roger/corpora.html), Roger Mitton (free to use)
- [Lists of common misspellings](https://en.wikipedia.org/wiki/Wikipedia:Lists_of_common_misspellings), Wikipedia (CC BY-SA 4.0)
