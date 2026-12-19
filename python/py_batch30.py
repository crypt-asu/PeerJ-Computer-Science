# 3. write py_batch30.py
import numpy as np
from sklearn.datasets import load_iris
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LogisticRegression
from sklearn.preprocessing import StandardScaler
import time
from desilofhe import Engine


# ─────────────────────────────────────────────────────────────────
# Standalone Fonksiyonları
# ─────────────────────────────────────────────────────────────────

def chebyshev_coeffs_step(degree: int, delta: float = 0.05):
    from scipy.fftpack import dct
    n = degree + 1
    x = np.cos(np.pi * (np.arange(n) + 0.5) / n)
    y = np.where(x > 0, 1.0, 0.0)
    c = dct(y, type=2, norm='ortho')
    c[0] /= np.sqrt(2)
    c *= (np.sqrt(2.0 / n))
    return c


def eval_chebyshev_plaintext(coeffs, x):
    T = [np.ones_like(x), x]
    for i in range(2, len(coeffs)):
        T.append(2 * x * T[i-1] - T[i-2])
    res = np.zeros_like(x)
    for i, c in enumerate(coeffs):
        res += c * T[i]
    return res


def prepare_data():
    print("[*] Iris veriseti yükleniyor ve model eğitiliyor...")
    iris = load_iris()
    X, y = iris.data, iris.target
    y_bin = (y == 0).astype(int)
    scaler = StandardScaler()
    X_scaled = scaler.fit_transform(X)
    X_train, X_test, y_train, y_test = train_test_split(
        X_scaled, y_bin, test_size=0.2, random_state=42
    )
    clf = LogisticRegression(random_state=42)
    clf.fit(X_train, y_train)
    weights = clf.coef_[0]
    bias = clf.intercept_[0]
    train_acc = clf.score(X_train, y_train)
    test_acc = clf.score(X_test, y_test)
    print(f"[✓] Model Eğitildi. Train acc: {train_acc:.4f}, Test acc: {test_acc:.4f}")
    return X_test, y_test, weights, bias, scaler, clf


def run_bootstrapped_fhe_batched():
    X_test, y_test, weights, bias, scaler, clf = prepare_data()

    print("\n" + "=" * 70)
    print("  BLEACH + Bootstrapping: Batch Paketleme ile Optimize FHE")
    print("=" * 70)

    # ─────────────────────────────────────────────────────────────────
    # ADIM 0: FHE Engine + Bootstrap Anahtarları
    # ─────────────────────────────────────────────────────────────────
    print("\n[ADIM 0] FHE Engine (bootstrap destekli) başlatılıyor...")
    t0 = time.time()

    engine = Engine(use_bootstrap=True)
    print("  → Secret key üretiliyor...")
    sk = engine.create_secret_key()
    print("  → Public key üretiliyor...")
    pk = engine.create_public_key(sk)
    print("  → Relinearization key üretiliyor...")
    rk = engine.create_relinearization_key(sk)
    print("  → Conjugation key üretiliyor...")
    conj_key = engine.create_conjugation_key(sk)
    print("  → Lossy Bootstrap key üretiliyor (bu biraz sürebilir)...")
    t_bk = time.time()
    lbk = engine.create_lossy_bootstrap_key(sk, stage_count=3)
    print(f"  → Bootstrap key hazır. Süre: {time.time() - t_bk:.2f} sn")

    total_setup = time.time() - t0
    print(f"\n[✓] Tüm anahtarlar hazır. Toplam kurulum süresi: {total_setup:.2f} sn")
    print(f"    Slot sayısı: {engine.slot_count}")
    print(f"    Maksimum level: {engine.max_level}")

    step_coeffs = chebyshev_coeffs_step(degree=15, delta=0.05)

    n_samples = min(30, len(X_test))
    n_features = 4
    # Her örnek stride kadar slot kullanıyor, özellikler arka arkaya
    # Örnek i, özellik j → slot[i * stride + j]
    stride = n_features  # 4 — örnekler arasında boşluk yok, bitişik

    print(f"\n{'=' * 70}")
    print(f"  Paketleme: {n_samples} örnek × {n_features} özellik")
    print(f"  Toplam kullanılan slot: {n_samples * stride} / {engine.slot_count}")
    print(f"  Şifreleme sayısı: {n_features} ct (önceki: {n_samples * n_features} ct)")
    print(f"{'=' * 70}")

    # ─────────────────────────────────────────────────────────────────
    # ADIM 1: Tüm örnekleri 4 ciphertext'e paketle
    # ─────────────────────────────────────────────────────────────────
    # ct_feat[j] → tüm örneklerin j. özelliğini içeriyor
    # ct_feat[j][slot i] = X_test[i][j]
    print("\n[ADIM 1] Batch şifreleme...")
    t_inf0 = time.time()   # [R2-D3/K15] şifreli çıkarım toplam süresi başlangıcı
    t_enc = time.time()

    ct_feat = []
    for j in range(n_features):
        arr = np.zeros(engine.slot_count)
        for i in range(n_samples):
            arr[i] = X_test[i][j]   # örnek i'nin j. özelliği → slot i
        ct = engine.encrypt(arr, pk)
        ct_feat.append(ct)

    print(f"  → {n_features} ciphertext ile {n_samples} örnek şifrelendi.")
    print(f"  → Şifreleme süresi: {time.time() - t_enc:.2f} sn")

    # ─────────────────────────────────────────────────────────────────
    # ADIM 2: Şifreli wx + b — tüm örnekler paralel
    # ─────────────────────────────────────────────────────────────────
    print("\n[ADIM 2] Şifreli wx + b hesaplanıyor (tüm örnekler paralel)...")
    t_wx = time.time()

    level = engine.max_level
    ct_dot = None

    for j, w in enumerate(weights):
        # w[j] tüm slotlara aynı değer → örnek i'nin j. özelliğiyle çarpılıyor
        w_arr = np.full(engine.slot_count, w)
        pt_w = engine.encode(w_arr, level)
        ct_wx_j = engine.multiply(ct_feat[j], pt_w)
        if ct_dot is None:
            ct_dot = ct_wx_j
        else:
            ct_dot = engine.add(ct_dot, ct_wx_j)

    # Bias: tüm slotlara aynı bias
    b_arr = np.full(engine.slot_count, bias)
    pt_b = engine.encode(b_arr, ct_dot.level)
    ct_logit = engine.add(ct_dot, pt_b)

    print(f"  → Level (wx+b sonrası): {ct_logit.level}")

    # ─────────────────────────────────────────────────────────────────
    # ADIM 3 [K1: Editör, R2-D3]: Normalizasyon — bootstrap'tan ÖNCE
    # (DesiloFHE bootstrap girdisi [-1, 1] aralığında olmalı)
    # ─────────────────────────────────────────────────────────────────
    print(f"  → wx + b süresi: {time.time() - t_wx:.2f} sn")
    print(f"\n[ADIM 3] Normalizasyon (bootstrap öncesi, tüm örnekler paralel)...")
    t_nm = time.time()

    scale_factor = 20.0
    s_arr = np.full(engine.slot_count, 1.0 / scale_factor)
    pt_s = engine.encode(s_arr, ct_logit.level)
    ct_norm = engine.multiply(ct_logit, pt_s)
    print(f"  → Level (normalize sonrası): {ct_norm.level}")

    # [K1] Bootstrap girdisinin beklenen büyüklüğü (plaintext kontrol; şifreli veriye dokunmaz)
    z_all = np.array([np.dot(X_test[i], weights) + bias for i in range(n_samples)])
    boot_in_max = float(np.max(np.abs(z_all))) / scale_factor
    print(f"  → [K1] Bootstrap girdisi max |z/{scale_factor:g}| (plaintext) = {boot_in_max:.4f}  (sınır: 1.0)")
    assert boot_in_max <= 1.0, "Bootstrap girdisi [-1, 1] dışında"

    # ADIM 4: Bootstrap — tek seferde tüm örnekler
    if ct_norm.level <= 25:
        print(f"\n[ADIM 4] Bootstrap (tek seferlik, tüm örnekler)...")
        print(f"  Mevcut level: {ct_norm.level}")
        t_bs = time.time()
        ct_norm_intt_bs0 = engine.intt(ct_norm)
        ct_norm = engine.lossy_bootstrap(ct_norm_intt_bs0, rk, conj_key, lbk)
        print(f"  → Yeni level: {ct_norm.level}  (süre: {time.time() - t_bs:.2f} sn)")

    if ct_norm.level < 5:
        print(f"  [BOOTSTRAP] Chebyshev öncesi level düşük ({ct_norm.level}), bootstrap...")
        t_bs2 = time.time()
        ct_norm_intt_bs = engine.intt(ct_norm)
        ct_norm = engine.lossy_bootstrap(ct_norm_intt_bs, rk, conj_key, lbk)
        print(f"  → Yeni level: {ct_norm.level}  (süre: {time.time() - t_bs2:.2f} sn)")

    # Chebyshev step fonksiyonu (orijinal koddaki gibi: INTT, sonra polinom)
    t_poly = time.time()
    ct_norm_intt = engine.intt(ct_norm)
    ct_pred = engine.evaluate_chebyshev_polynomial(
        ct_norm_intt, step_coeffs.tolist(), rk
    )
    print(f"  → Chebyshev polinom (INTT dahil) süresi: {time.time() - t_poly:.2f} sn")

    # ─────────────────────────────────────────────────────────────────
    # ADIM 5: Şifre çözme — tüm örnekler tek decrypt
    # ─────────────────────────────────────────────────────────────────
    print(f"\n[ADIM 5] Şifre çözme (tek decrypt, tüm örnekler)...")
    t_dec = time.time()
    result = engine.decrypt(ct_pred, sk)
    print(f"  → Şifre çözme süresi: {time.time() - t_dec:.2f} sn")
    print(f"  → Şifreli çıkarım toplam süresi (şifrelemeden şifre çözmeye): {time.time() - t_inf0:.2f} sn")

    # ─────────────────────────────────────────────────────────────────
    # Sonuçları ayıkla ve raporla
    # ─────────────────────────────────────────────────────────────────
    print(f"\n{'=' * 70}")
    print(f"  Sonuçlar")
    print(f"{'=' * 70}")

    correct_count = 0   # [K2: Reviewer 2] başarı = FHE tahmini == GERÇEK ETİKET
    agree_count = 0     # [K2] FHE tahmini == düz metin tahmini (ayrı raporlanır)
    for i in range(n_samples):
        fhe_val = result[i]   # örnek i → slot i
        fhe_class = int(np.round(fhe_val))
        fhe_class = max(0, min(1, fhe_class))

        # Plaintext doğrulama
        logit_pt = np.dot(X_test[i], weights) + bias
        pred_pt = 1 if logit_pt > 0 else 0
        actual = y_test[i]
        match = fhe_class == actual    # [K2] gerçek etikete göre
        agree = fhe_class == pred_pt   # [K2] düz metin tahminiyle uyum

        if match:
            correct_count += 1
        if agree:
            agree_count += 1

        print(f"\n  Örnek {i + 1}/{n_samples}")
        print(f"    Özellikler: [{', '.join(f'{v:.3f}' for v in X_test[i])}]")
        print(f"    Gerçek sınıf: {actual}  |  Plaintext tahmin: {pred_pt}")
        print(f"    FHE ham değer: {fhe_val:.6f}")
        print(f"    FHE tahmin: {fhe_class} {'✓' if match else '✗'}  (gerçek etikete göre)")
        print(f"    Düz metin tahminiyle uyum: {'✓' if agree else '✗'}")

    print(f"\n{'=' * 70}")
    print(f"  SONUÇ (gerçek etikete göre): {correct_count}/{n_samples} doğru tahmin")
    print(f"  Doğruluk (gerçek etikete göre): {correct_count / n_samples * 100:.1f}%")
    print(f"  FHE ile düz metin tahmini uyumu: {agree_count}/{n_samples}")  # [K2]
    print(f"{'=' * 70}")

    if correct_count == n_samples:
        print("\n[✓] TÜM ŞİFRELİ TAHMİNLER DOĞRU! SIMD bootstrapping başarılı.")
    else:
        print(f"\n[!] {n_samples - correct_count} tahmin gerçek etiketle uyuşmadı.")


if __name__ == "__main__":
    run_bootstrapped_fhe_batched()
