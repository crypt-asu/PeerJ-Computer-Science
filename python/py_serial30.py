# 3. write py_serial30.py
import numpy as np
from sklearn.datasets import load_iris
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LogisticRegression
from sklearn.preprocessing import StandardScaler
import time
from desilofhe import Engine

# ─────────────────────────────────────────────────────────────────
def chebyshev_coeffs_step(degree: int, delta: float = 0.05):
    """
    Step fonksiyonu için Chebyshev katsayılarını hesaplar.
    step(x) = 1 if x > 0 else 0
    """
    from scipy.fftpack import dct

    # Grid points
    n = degree + 1
    x = np.cos(np.pi * (np.arange(n) + 0.5) / n)

    # Target function (step at 0)
    # x in [-1, 1]
    y = np.where(x > 0, 1.0, 0.0)

    # DCT to find coefficients
    c = dct(y, type=2, norm='ortho')
    # Normalize for standard Chebyshev definition
    c[0] /= np.sqrt(2)
    c *= (np.sqrt(2.0 / n))
    return c
def eval_chebyshev_plaintext(coeffs, x):
    """Plaintext Chebyshev değerlendirmesi (Validation için)"""
    T = [np.ones_like(x), x]
    for i in range(2, len(coeffs)):
        T.append(2 * x * T[i-1] - T[i-2])

    res = np.zeros_like(x)
    for i, c in enumerate(coeffs):
        res += c * T[i]
    return res
def prepare_data():
    """Iris veriseti üzerinde Logistic Regression eğit."""
    print("[*] Iris veriseti yükleniyor ve model eğitiliyor...")
    iris = load_iris()
    X, y = iris.data, iris.target
    # Binary sınıflandırma: Setosa (0) = 1, Diğerleri = 0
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
def run_bootstrapped_fhe():
    X_test, y_test, weights, bias, scaler, clf = prepare_data()
    print("\n" + "=" * 70)
    print("  Bootstrapping: Gerçek FHE Iris Sınıflandırma")
    print("=" * 70)
    # ─────────────────────────────────────────────────────────────────
    # ADIM 0: FHE Engine + Bootstrap Anahtarları
    # ─────────────────────────────────────────────────────────────────
    print("\n[ADIM 0] FHE Engine (bootstrap destekli) başlatılıyor...")
    t0 = time.time()
    # Bootstrapping-enabled motor (Parametreler kütüphane tarafından sabitlenmiştir)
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
    # Chebyshev katsayıları
    step_coeffs = chebyshev_coeffs_step(degree=15, delta=0.05)
    # ─────────────────────────────────────────────────────────────────
    # Birden fazla test örneği üzerinde ardışık FHE inference
    # ─────────────────────────────────────────────────────────────────
    n_samples = min(30, len(X_test))
    print(f"\n{'=' * 70}")
    print(f"  {n_samples} test örneği üzerinde şifreli tahmin")
    print(f"{'=' * 70}")
    correct_count = 0   # [K2: Reviewer 2] başarı = FHE tahmini == GERÇEK ETİKET
    agree_count = 0     # [K2] FHE tahmini == düz metin tahmini (ayrı raporlanır)
    level = engine.max_level
    for idx in range(n_samples):
        sample = X_test[idx]
        actual = y_test[idx]
        # Plaintext tahmin (doğrulama için)
        logit_pt = np.dot(sample, weights) + bias
        pred_pt = 1 if logit_pt > 0 else 0
        print(f"\n--- Örnek {idx + 1}/{n_samples} ---")
        print(f"  Özellikler: [{', '.join(f'{v:.3f}' for v in sample)}]")
        print(f"  Gerçek sınıf: {actual}  |  Plaintext tahmin: {pred_pt}")
        # ─── ADIM 1: Şifreleme ───
        t_enc = time.time()
        cts = []
        for f_val in sample:
            arr = np.zeros(engine.slot_count)
            arr[0] = f_val
            ct = engine.encrypt(arr, pk)
            cts.append(ct)
        # ─── ADIM 2: Şifreli wx + b ───
        ct_dot = None
        for i, w in enumerate(weights):
            w_arr = np.zeros(engine.slot_count)
            w_arr[0] = w
            pt_w = engine.encode(w_arr, level)
            ct_wx_i = engine.multiply(cts[i], pt_w)
            if ct_dot is None:
                ct_dot = ct_wx_i
            else:
                ct_dot = engine.add(ct_dot, ct_wx_i)
        # Bias ekleme
        b_arr = np.zeros(engine.slot_count)
        b_arr[0] = bias
        pt_b = engine.encode(b_arr, ct_dot.level)
        ct_logit = engine.add(ct_dot, pt_b)
        print(f"  Level (wx+b sonrası): {ct_logit.level}")
        # ─── ADIM 3 [K1: Editör, R2-D3]: Normalizasyon — bootstrap'tan ÖNCE ───
        # Logit'i [-1, 1] aralığına normalize et (DesiloFHE bootstrap girdisi [-1, 1] olmalı)
        scale_factor = 20.0
        s_arr = np.zeros(engine.slot_count)
        s_arr[0] = 1.0 / scale_factor
        pt_s = engine.encode(s_arr, ct_logit.level)
        ct_norm = engine.multiply(ct_logit, pt_s)
        print(f"  Level (normalize sonrası): {ct_norm.level}")
        # [K1] Bootstrap girdisinin beklenen büyüklüğü (plaintext kontrol; şifreli veriye dokunmaz)
        boot_in_max = abs(logit_pt) / scale_factor
        print(f"  [K1] Bootstrap girdisi |z/{scale_factor:g}| (plaintext) = {boot_in_max:.4f}  (sınır: 1.0)")
        assert boot_in_max <= 1.0, "Bootstrap girdisi [-1, 1] dışında"
        # ─── ADIM 4: Bootstrap (level yenileme) ───
        # Bootstrapping'i GÖSTERMEK için eşiği yüksek tutuyoruz (25 ve altı)
        if ct_norm.level <= 25:
            print(f"  [BOOTSTRAP] Seviye yenileniyor (Mevcut Seviye: {ct_norm.level})...")
            t_bs = time.time()
            ct_norm_intt_bs0 = engine.intt(ct_norm)
            ct_norm = engine.lossy_bootstrap(
                ct_norm_intt_bs0, rk, conj_key, lbk
            )
            print(f"  [BOOTSTRAP] Yeni level: {ct_norm.level}  (süre: {time.time() - t_bs:.2f} sn)")
        # Level yeterliliğini kontrol et, gerekirse tekrar bootstrap (girdi zaten [-1, 1] içinde)
        if ct_norm.level < 5:
            print(f"  [BOOTSTRAP] Chebyshev öncesi level düşük ({ct_norm.level}), bootstrap...")
            t_bs2 = time.time()
            ct_norm_intt_bs = engine.intt(ct_norm)
            ct_norm = engine.lossy_bootstrap(
                ct_norm_intt_bs, rk, conj_key, lbk
            )
            print(f"  [BOOTSTRAP] Yeni level: {ct_norm.level}  (süre: {time.time() - t_bs2:.2f} sn)")
        # Chebyshev step fonksiyonu (orijinal koddaki gibi: INTT, sonra polinom)
        ct_norm_intt = engine.intt(ct_norm)
        ct_pred = engine.evaluate_chebyshev_polynomial(
            ct_norm_intt, step_coeffs.tolist(), rk
        )
        # ─── ADIM 5: Şifre çözme ───
        result = engine.decrypt(ct_pred, sk)
        fhe_val = result[0]
        fhe_class = int(np.round(fhe_val))
        fhe_class = max(0, min(1, fhe_class))  # 0 veya 1'e clamp
        t_total = time.time() - t_enc
        match = fhe_class == actual    # [K2] gerçek etikete göre
        agree = fhe_class == pred_pt   # [K2] düz metin tahminiyle uyum
        if match:
            correct_count += 1
        if agree:
            agree_count += 1
        print(f"  FHE ham değer: {fhe_val:.6f}")
        print(f"  FHE tahmin: {fhe_class} {'✓' if match else '✗'} (gerçek etikete göre)  (süre: {t_total:.2f} sn)")
        print(f"  Düz metin tahminiyle uyum: {'✓' if agree else '✗'}")
    # ─── Özet ───
    print(f"\n{'=' * 70}")
    print(f"  SONUÇ (gerçek etikete göre): {correct_count}/{n_samples} doğru tahmin")
    print(f"  Doğruluk (gerçek etikete göre): {correct_count / n_samples * 100:.1f}%")
    print(f"  FHE ile düz metin tahmini uyumu: {agree_count}/{n_samples}")  # [K2]
    print(f"{'=' * 70}")
    if correct_count == n_samples:
        print("\n[✓] TÜM ŞİFRELİ TAHMİNLER DOĞRU! Bootstrapping başarılı.")
    else:
        print(f"\n[!] {n_samples - correct_count} tahmin gerçek etiketle uyuşmadı.")
if __name__ == "__main__":
    run_bootstrapped_fhe()
