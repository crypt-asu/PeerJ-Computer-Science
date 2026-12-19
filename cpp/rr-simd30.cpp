
#include "openfhe.h"
#include <complex>
#include <iostream>
#include <iomanip>
#include <vector>
#include <chrono>
using namespace lbcrypto;
using namespace std::chrono;

using Clock = high_resolution_clock;
using Ms    = duration<double, std::milli>;

void IrisFunctionalBootstrapping() {

    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetSecretKeyDist(SPARSE_TERNARY);
    parameters.SetSecurityLevel(HEStd_128_classic);
    parameters.SetRingDim(1 << 16);   // [duzeltme] hucre 20 logunda calisan kaynakla ayni (n=65536); 1<<13 HEStd_128_classic ile calismaz
    parameters.SetNumLargeDigits(3);
    parameters.SetKeySwitchTechnique(HYBRID);
    parameters.SetScalingModSize(45);
    parameters.SetScalingTechnique(FIXEDMANUAL);
    parameters.SetFirstModSize(46);

    std::vector<uint32_t> levelBudget = {4, 2};
    std::vector<uint32_t> bsgsDim     = {0, 0};
    int bits = 5;
    int p    = 32;

    usint depth = levelBudget[0] + levelBudget[1] + 1 + 5 + 4 + bits + 2;
    parameters.SetMultiplicativeDepth(depth);

    std::cout << "\n========================================" << std::endl;
    std::cout << "  SIMD CKKS — Anahtar Kurulum" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "  p (modul)           : " << p << "  (guvenli aralik: (-16, +16))" << std::endl;
    std::cout << "  bits                : " << bits << std::endl;
    std::cout << "  depth               : " << depth << std::endl;

    auto t_setup_start = Clock::now();

    auto t_ctx_start = Clock::now();   // [K18] ek zamanlayici
    CryptoContext<DCRTPoly> cc = GenCryptoContext(parameters);
    cc->Enable(PKE);
    cc->Enable(KEYSWITCH);
    cc->Enable(LEVELEDSHE);
    cc->Enable(ADVANCEDSHE);
    cc->Enable(FHE);
    cc->Enable(FBTS);

    auto t_ctx_end = Clock::now();   // [K18]
    int numSlots = cc->GetRingDimension() / 2;
    auto t_fbsetup_start = Clock::now();   // [K18]
    cc->EvalFuncBootstrapSetup(levelBudget, bsgsDim, numSlots, bits);
    auto t_fbsetup_end = Clock::now();   // [K18]

    auto t_keygen_start = Clock::now();
    auto keyPair = cc->KeyGen();
    cc->EvalMultKeyGen(keyPair.secretKey);
    auto t_keygen_end = Clock::now();

    auto t_bskey_start = Clock::now();
    cc->EvalBootstrapKeyGen(keyPair.secretKey, numSlots);
    auto t_bskey_end = Clock::now();

    // Rotasyon anahtarlari: iç çarpim toplamı için (önceki kodla aynı)
    auto t_rot_start = Clock::now();   // [K18]
    cc->EvalRotateKeyGen(keyPair.secretKey, {1, 2});
    auto t_rot_end = Clock::now();   // [K18]

    auto t_setup_end = Clock::now();

    double t_keygen = duration_cast<Ms>(t_keygen_end - t_keygen_start).count();
    double t_bskey  = duration_cast<Ms>(t_bskey_end  - t_bskey_start).count();
    double t_setup  = duration_cast<Ms>(t_setup_end  - t_setup_start).count();
    double t_ctx     = duration_cast<Ms>(t_ctx_end - t_ctx_start).count();          // [K18]
    double t_fbsetup = duration_cast<Ms>(t_fbsetup_end - t_fbsetup_start).count();  // [K18]
    double t_rot     = duration_cast<Ms>(t_rot_end - t_rot_start).count();          // [K18]

    std::cout << "  Ring boyutu (n)     : " << cc->GetRingDimension() << std::endl;
    std::cout << "  Slot sayisi         : " << numSlots << std::endl;
    std::cout << "  Carpim derinligi    : " << depth << std::endl;
    std::cout << "  Key uretimi         : " << std::fixed << std::setprecision(2) << t_keygen << " ms" << std::endl;
    std::cout << "  Bootstrap key       : " << std::fixed << std::setprecision(2) << t_bskey  << " ms" << std::endl;
    std::cout << "  Baglam uretimi      : " << std::fixed << std::setprecision(2) << t_ctx << " ms" << std::endl;       // [K18]
    std::cout << "  FBTS kurulumu       : " << std::fixed << std::setprecision(2) << t_fbsetup << " ms" << std::endl;   // [K18]
    std::cout << "  Rotasyon anahtari   : " << std::fixed << std::setprecision(2) << t_rot << " ms" << std::endl;       // [K18]
    std::cout << "  Toplam kurulum      : " << std::fixed << std::setprecision(2) << t_setup  << " ms" << std::endl;

    // ── Veri ──────────────────────────────────────────────────────────────
    // 30 ornek x 4 ozellik
    std::vector<std::vector<double>> all_features = {
        {  0.3110,  -0.5924,   0.5354,   0.0009},
        { -0.1737,   1.7096,  -1.1697,  -1.1838},
        {  2.2497,  -1.0528,   1.7858,   1.4488},
        {  0.1898,  -0.3622,   0.4217,   0.3958},
        {  1.1592,  -0.5924,   0.5922,   0.2641},
        { -0.5372,   0.7888,  -1.2834,  -1.0522},
        { -0.2948,  -0.3622,  -0.0898,   0.1325},
        {  1.2803,   0.0982,   0.7628,   1.4488},
        {  0.4322,  -1.9736,   0.4217,   0.3958},
        { -0.0525,  -0.8226,   0.0807,   0.0009},
        {  0.7957,   0.3284,   0.7628,   1.0539},
        { -1.2642,  -0.1320,  -1.3402,  -1.4471},
        { -0.4160,   1.0190,  -1.3971,  -1.3154},
        { -1.1430,   0.0982,  -1.2834,  -1.4471},
        { -0.9007,   1.7096,  -1.2834,  -1.1838},
        {  0.5533,   0.5586,   0.5354,   0.5274},
        {  0.7957,  -0.1320,   1.1606,   1.3172},
        { -0.2948,  -1.2830,   0.0807,  -0.1308},
        { -0.1737,  -0.5924,   0.4217,   0.1325},
        {  0.6745,  -0.5924,   1.0469,   1.3172},
        { -1.3854,   0.3284,  -1.2266,  -1.3154},
        {  0.3110,  -0.1320,   0.6491,   0.7907},
        { -1.0218,   0.7888,  -1.2266,  -1.0522},
        {  0.6745,  -0.5924,   1.0469,   1.1856},
        {  2.4920,   1.7096,   1.5016,   1.0539},
        {  1.0380,  -0.1320,   0.8196,   1.4488},
        {  1.0380,  -1.2830,   1.1606,   0.7907},
        {  1.1592,   0.3284,   1.2175,   1.4488},
        { -1.2642,  -0.1320,  -1.3402,  -1.1838},
        { -1.2642,   0.0982,  -1.2266,  -1.3154}
    };
    std::vector<int> true_labels = {0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 1};
    std::vector<double> weights  = {-1.0183, 1.1725, -1.6753, -1.5359};
    double bias = -2.4196;

    int n_samples  = (int)all_features.size();
    int n_features = 4;

    // LUT fonksiyonu — p=32 icin esik 16
    auto f_lut = [](double x) -> double {
        return (x < 16.0) ? 1.0 : 0.0;
    };

    usint targetLevel = depth - levelBudget[1];

    // ── Plaintext doğrulama ───────────────────────────────────────────────
    std::cout << "\n  Plaintext logitler (dogrulama):" << std::endl;
    std::vector<int> pred_pt_all(n_samples);
    for (int i = 0; i < n_samples; i++) {
        double logit_pt = bias;
        for (int j = 0; j < n_features; j++) logit_pt += weights[j] * all_features[i][j];
        pred_pt_all[i] = (logit_pt > 0.0) ? 1 : 0;
        bool in_range = (logit_pt > -16.0 && logit_pt < 16.0);
        std::cout << "    Ornek " << (i+1) << ": logit=" << std::fixed << std::setprecision(4)
                  << logit_pt << (in_range ? "  [OK]" : "  [ARALIK DISI]")
                  << "  pred=" << pred_pt_all[i] << std::endl;
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "  SIMD Batch Sifreli Cikarim" << std::endl;
    std::cout << "  Strateji: ct_feat[j][slot_i] = ornek_i ozellik_j" << std::endl;
    std::cout << "  " << n_samples << " ornek PARALEL, 1 bootstrap" << std::endl;
    std::cout << "========================================" << std::endl;

    // ── ADIM 1: SIMD Batch Sifreleme ──────────────────────────────────────
    // ct_feat[j]: tum orneklerin j. ozelligi tek bir ciphertext'e
    // slot[i] = all_features[i][j]
    auto t_enc_start = Clock::now();

    std::vector<Ciphertext<DCRTPoly>> ct_feat(n_features);
    for (int j = 0; j < n_features; j++) {
        std::vector<std::complex<double>> slot_vec(numSlots, {0.0, 0.0});
        for (int i = 0; i < n_samples; i++) {
            slot_vec[i] = {all_features[i][j], 0.0};
        }
        Plaintext ptxt = cc->MakeCKKSPackedPlaintext(slot_vec, 1, 0, nullptr, numSlots);
        ct_feat[j] = cc->Encrypt(keyPair.publicKey, ptxt);
    }

    auto t_enc_end = Clock::now();
    double dt_enc = duration_cast<Ms>(t_enc_end - t_enc_start).count();
    std::cout << "\n[1] SIMD Batch Sifreleme   : " << std::fixed << std::setprecision(2)
              << dt_enc << " ms  (" << n_features << " ct, " << n_samples << " ornek paralel)" << std::endl;

    // ── ADIM 2: SIMD wx — her agirlik tum slot'lara yayilir ───────────────
    // w[j] tum slot'larda ayni deger → ct_feat[j] ile carpilinca
    // slot[i] = w[j] * ornek_i_ozellik_j
    auto t_mult_start = Clock::now();

    Ciphertext<DCRTPoly> ct_dot;
    bool first = true;
    for (int j = 0; j < n_features; j++) {
        // w[j] tum slot'lara yayilmis plaintext
        std::vector<std::complex<double>> w_vec(numSlots, {weights[j], 0.0});
        Plaintext ptxt_w = cc->MakeCKKSPackedPlaintext(w_vec, 1, 0, nullptr, numSlots);

        auto ct_wx_j = cc->EvalMult(ct_feat[j], ptxt_w);
        cc->RescaleInPlace(ct_wx_j);

        if (first) { ct_dot = ct_wx_j; first = false; }
        else       { ct_dot = cc->EvalAdd(ct_dot, ct_wx_j); }
    }
    // ct_dot[i] = sum_j(w[j] * x[i][j]) = w^T x[i]  tum ornekler icin

    auto t_mult_end = Clock::now();
    double dt_mult = duration_cast<Ms>(t_mult_end - t_mult_start).count();
    std::cout << "[2] SIMD EvalMult+Add      : " << std::fixed << std::setprecision(2)
              << dt_mult << " ms  (tum ornekler paralel)" << std::endl;

    // ── ADIM 3: Bias — tum slot'lara ayni deger ───────────────────────────
    // bias skaler olarak tum slot'lara eklenir
    auto t_bias_start = Clock::now();
    auto ct_logit = cc->EvalAdd(ct_dot, bias);
    auto t_bias_end = Clock::now();
    double dt_bias = duration_cast<Ms>(t_bias_end - t_bias_start).count();
    std::cout << "[3] Bias ekleme (SIMD)     : " << std::fixed << std::setprecision(2)
              << dt_bias << " ms  (Level: " << ct_logit->GetLevel() << ")" << std::endl;

    // ── ADIM 4: Level hizalama ─────────────────────────────────────────────
    auto t_align_start = Clock::now();
    while (ct_logit->GetLevel() < targetLevel)
        cc->LevelReduceInPlace(ct_logit, nullptr);
    auto t_align_end = Clock::now();
    double dt_align = duration_cast<Ms>(t_align_end - t_align_start).count();
    std::cout << "[4] Level hizalama         : " << std::fixed << std::setprecision(2)
              << dt_align << " ms  (Level: " << ct_logit->GetLevel() << "/" << targetLevel << ")" << std::endl;

    // ── ADIM 5: TEK Bootstrap — 30 ornek paralel ───────────────────────────
    // EvalFuncBootstrap ct_logit uzerinde calisir
    // Her slot[i] bagimsiz olarak f(logit_i) hesaplanir — SIMD
    auto t_bs_start = Clock::now();
    auto ct_result = cc->EvalFuncBootstrap(ct_logit, f_lut, p, 1);
    auto t_bs_end = Clock::now();
    double dt_bs = duration_cast<Ms>(t_bs_end - t_bs_start).count();
    std::cout << "[5] EvalFuncBootstrap(SIMD): " << std::fixed << std::setprecision(2)
              << dt_bs << " ms  (1 kez, " << n_samples << " ornek paralel)" << std::endl;

    // ── ADIM 6: Tek Decrypt — tum sonuclar ────────────────────────────────
    auto t_dec_start = Clock::now();
    Plaintext pt_result;
    cc->Decrypt(keyPair.secretKey, ct_result, &pt_result);
    pt_result->SetLength(n_samples);
    auto t_dec_end = Clock::now();
    double dt_dec = duration_cast<Ms>(t_dec_end - t_dec_start).count();
    std::cout << "[6] Sifre cozme (tek)      : " << std::fixed << std::setprecision(2)
              << dt_dec << " ms" << std::endl;

    // ── Sonuclari ayikla ──────────────────────────────────────────────────
    auto fhe_values = pt_result->GetCKKSPackedValue();

    std::cout << "\n========================================" << std::endl;
    std::cout << "  Sonuclar  (slot[i] = ornek i)" << std::endl;
    std::cout << "========================================" << std::endl;

    int correct = 0;   // [K2: Reviewer 2] basari = FHE tahmini == GERCEK ETIKET
    int agree   = 0;   // [K2] FHE tahmini == duz metin tahmini (ayri raporlanir)
    double total_infer = dt_enc + dt_mult + dt_bias + dt_align + dt_bs + dt_dec;

    for (int i = 0; i < n_samples; i++) {
        double fhe_val = fhe_values[i].real();
        int fhe_pred   = (fhe_val > 0.5) ? 1 : 0;
        bool match     = (fhe_pred == true_labels[i]);    // [K2] gercek etikete gore
        bool agrees    = (fhe_pred == pred_pt_all[i]);    // [K2] duz metin tahminiyle uyum
        if (match)  correct++;
        if (agrees) agree++;

        std::cout << "  Ornek " << (i+1) << ": "
                  << "logit=" << std::fixed << std::setprecision(4) << (bias + [&](){
                        double s = 0;
                        for (int j = 0; j < n_features; j++) s += weights[j]*all_features[i][j];
                        return s;
                     }())
                  << "  FHE=" << std::fixed << std::setprecision(6) << fhe_val
                  << "  pred=" << fhe_pred
                  << "  gercek=" << true_labels[i]
                  << (match ? "  [OK]" : "  [HATA]")             // [K2] gercek etikete gore
                  << (agrees ? "  [pt-uyum]" : "  [pt-FARKLI]") << std::endl;
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "  HESAPLAMA PROFILI  (SIMD, " << n_samples << " ornek)" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Anahtar kurulum (toplam) : " << t_setup   << " ms" << std::endl;
    std::cout << "    -- Key uretimi         : " << t_keygen  << " ms" << std::endl;
    std::cout << "    -- Bootstrap key       : " << t_bskey   << " ms" << std::endl;
    std::cout << "    -- Baglam uretimi      : " << t_ctx     << " ms" << std::endl;   // [K18]
    std::cout << "    -- FBTS kurulumu       : " << t_fbsetup << " ms" << std::endl;   // [K18]
    std::cout << "    -- Rotasyon anahtari   : " << t_rot     << " ms" << std::endl;   // [K18]
    std::cout << "  --------------------------------" << std::endl;
    std::cout << "  Sifreli cikarim (toplam) : " << total_infer << " ms" << std::endl;
    std::cout << "    -- SIMD Sifreleme      : " << dt_enc   << " ms  (" << n_features << " ct)" << std::endl;
    std::cout << "    -- SIMD EvalMult+Add   : " << dt_mult  << " ms" << std::endl;
    std::cout << "    -- Bias ekleme         : " << dt_bias  << " ms" << std::endl;
    std::cout << "    -- Level hizalama      : " << dt_align << " ms" << std::endl;
    std::cout << "    -- EvalFuncBootstrap   : " << dt_bs    << " ms  (1 kez, " << n_samples << " paralel)" << std::endl;
    std::cout << "    -- Sifre cozme         : " << dt_dec   << " ms" << std::endl;
    std::cout << "  --------------------------------" << std::endl;
    std::cout << "  Ornek basi amortize      : " << (total_infer / n_samples) << " ms" << std::endl;
    std::cout << "  Bootstrap orani          : " << (100.0 * dt_bs / total_infer) << " %" << std::endl;
    std::cout << "  ================================" << std::endl;
    std::cout << "  SONUC (gercek etikete gore): " << correct << "/" << n_samples
              << "  Dogruluk: " << (100.0 * correct / n_samples) << " %" << std::endl;
    std::cout << "  FHE ile duz metin tahmini uyumu: " << agree << "/" << n_samples << std::endl;  // [K2]
    std::cout << "========================================\n" << std::endl;
}

int main() {
    IrisFunctionalBootstrapping();
    return 0;
}
