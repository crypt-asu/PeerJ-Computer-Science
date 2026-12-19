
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
    parameters.SetRingDim(1 << 16);
    parameters.SetNumLargeDigits(3);
    parameters.SetKeySwitchTechnique(HYBRID);
    parameters.SetScalingModSize(45);
    parameters.SetScalingTechnique(FIXEDMANUAL);
    parameters.SetFirstModSize(46);

    std::vector<uint32_t> levelBudget = {4, 2};
    std::vector<uint32_t> bsgsDim     = {0, 0};
    int bits = 5;   // 2^5 = 32 = p  (p=16 ile logit=-11.16 sinir disina cikiyordu)
    int p    = 32;  // guvenli aralik: (-16, +16)

    usint depth = levelBudget[0] + levelBudget[1] + 1 + 5 + 4 + bits + 2;
    parameters.SetMultiplicativeDepth(depth);

    std::cout << "\n========================================" << std::endl;
    std::cout << "  Anahtar Kurulum" << std::endl;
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

    // p=32: z < 0 → z mod 32 ∈ (16, 32) → f=0 (sinif 0)
    //       z > 0 → z mod 32 ∈ ( 0, 16) → f=1 (sinif 1)
    auto f_lut = [](double x) -> double {
        return (x < 16.0) ? 1.0 : 0.0;
    };

    usint targetLevel = depth - levelBudget[1];

    int n_samples  = (int)all_features.size();
    int n_features = 4;

    double total_enc   = 0.0;
    double total_mult  = 0.0;
    double total_rot   = 0.0;
    double total_bias  = 0.0;
    double total_align = 0.0;
    double total_bs    = 0.0;
    double total_dec   = 0.0;
    double total_infer = 0.0;

    std::cout << "\n========================================" << std::endl;
    std::cout << "  Sifreli Cikarim  (" << n_samples << " ornek)" << std::endl;
    std::cout << "========================================" << std::endl;

    int correct = 0;   // [K2: Reviewer 2] basari = FHE tahmini == GERCEK ETIKET
    int agree   = 0;   // [K2] FHE tahmini == duz metin tahmini (ayri raporlanir)

    for (int idx = 0; idx < n_samples; idx++) {

        auto t_infer_start = Clock::now();

        const auto& feat = all_features[idx];
        int y_true = true_labels[idx];

        double logit_pt = bias;
        for (int j = 0; j < n_features; j++) logit_pt += weights[j] * feat[j];
        int pred_pt = (logit_pt > 0.0) ? 1 : 0;

        // Modul kisit kontrolu
        bool in_range = (logit_pt > -16.0 && logit_pt < 16.0);

        std::cout << "\n--- Ornek " << (idx+1) << "/" << n_samples << " ---" << std::endl;
        std::cout << "  Ozellikler     : [";
        for (int j = 0; j < n_features; j++)
            std::cout << std::fixed << std::setprecision(3) << feat[j] << (j<3?", ":"");
        std::cout << "]" << std::endl;
        std::cout << "  Gercek sinif   : " << y_true << std::endl;
        std::cout << "  Plaintext logit: " << std::fixed << std::setprecision(4) << logit_pt
                  << (in_range ? "  [aralik OK]" : "  [ARALIK DISI - HATA BEKLENIR]") << std::endl;
        std::cout << "  Plaintext pred : " << pred_pt << std::endl;

        auto t_enc_start = Clock::now();
        std::vector<std::complex<double>> f_vec(numSlots, 0);
        for (int j = 0; j < n_features; j++) f_vec[j] = {feat[j], 0.0};
        Plaintext ptxtF = cc->MakeCKKSPackedPlaintext(f_vec, 1, 0, nullptr, numSlots);
        auto ctxtFeatures = cc->Encrypt(keyPair.publicKey, ptxtF);
        auto t_enc_end = Clock::now();
        double dt_enc = duration_cast<Ms>(t_enc_end - t_enc_start).count();
        total_enc += dt_enc;
        std::cout << "  [1] Sifreleme        : " << std::fixed << std::setprecision(2) << dt_enc << " ms" << std::endl;

        auto t_mult_start = Clock::now();
        std::vector<std::complex<double>> w_vec(numSlots, 0);
        for (int j = 0; j < n_features; j++) w_vec[j] = {weights[j], 0.0};
        Plaintext ptxtW = cc->MakeCKKSPackedPlaintext(w_vec, 1, 0, nullptr, numSlots);
        auto ctxtMult = cc->EvalMult(ctxtFeatures, ptxtW);
        cc->RescaleInPlace(ctxtMult);
        auto t_mult_end = Clock::now();
        double dt_mult = duration_cast<Ms>(t_mult_end - t_mult_start).count();
        total_mult += dt_mult;
        std::cout << "  [2] EvalMult+Rescale : " << std::fixed << std::setprecision(2) << dt_mult << " ms" << std::endl;

        auto t_rot_start = Clock::now();
        auto ctxtSum = ctxtMult;
        for (int i = 0; i < 2; i++)
            ctxtSum = cc->EvalAdd(ctxtSum, cc->EvalAtIndex(ctxtSum, 1 << i));
        auto t_rot_end = Clock::now();
        double dt_rot = duration_cast<Ms>(t_rot_end - t_rot_start).count();
        total_rot += dt_rot;
        std::cout << "  [3] Rotasyon toplami : " << std::fixed << std::setprecision(2) << dt_rot << " ms" << std::endl;

        auto t_bias_start = Clock::now();
        auto ctxtLogit = cc->EvalAdd(ctxtSum, bias);
        auto t_bias_end = Clock::now();
        double dt_bias = duration_cast<Ms>(t_bias_end - t_bias_start).count();
        total_bias += dt_bias;
        std::cout << "  [4] Bias ekleme      : " << std::fixed << std::setprecision(2) << dt_bias << " ms"
                  << "  (Level: " << ctxtLogit->GetLevel() << ")" << std::endl;

        auto t_align_start = Clock::now();
        while (ctxtLogit->GetLevel() < targetLevel)
            cc->LevelReduceInPlace(ctxtLogit, nullptr);
        auto t_align_end = Clock::now();
        double dt_align = duration_cast<Ms>(t_align_end - t_align_start).count();
        total_align += dt_align;
        std::cout << "  [5] Level hizalama   : " << std::fixed << std::setprecision(2) << dt_align << " ms"
                  << "  (Level: " << ctxtLogit->GetLevel() << "/" << targetLevel << ")" << std::endl;

        auto t_bs_start = Clock::now();
        auto ctxtResult = cc->EvalFuncBootstrap(ctxtLogit, f_lut, p, 1);
        auto t_bs_end = Clock::now();
        double dt_bs = duration_cast<Ms>(t_bs_end - t_bs_start).count();
        total_bs += dt_bs;
        std::cout << "  [6] EvalFuncBootstrap: " << std::fixed << std::setprecision(2) << dt_bs << " ms" << std::endl;

        auto t_dec_start = Clock::now();
        Plaintext result;
        cc->Decrypt(keyPair.secretKey, ctxtResult, &result);
        result->SetLength(1);
        auto t_dec_end = Clock::now();
        double dt_dec = duration_cast<Ms>(t_dec_end - t_dec_start).count();
        total_dec += dt_dec;

        double fhe_val = result->GetCKKSPackedValue()[0].real();
        int fhe_pred   = (fhe_val > 0.5) ? 1 : 0;
        bool match     = (fhe_pred == y_true);   // [K2] gercek etikete gore
        bool agrees    = (fhe_pred == pred_pt);  // [K2] duz metin tahminiyle uyum
        if (match)  correct++;
        if (agrees) agree++;

        auto t_infer_end = Clock::now();
        double dt_infer = duration_cast<Ms>(t_infer_end - t_infer_start).count();
        total_infer += dt_infer;

        std::cout << "  [7] Sifre cozme      : " << std::fixed << std::setprecision(2) << dt_dec << " ms" << std::endl;
        std::cout << "  --------------------------------" << std::endl;
        std::cout << "  FHE ham deger   : " << std::fixed << std::setprecision(6) << fhe_val << std::endl;
        std::cout << "  FHE tahmin      : " << fhe_pred << (match ? "  [OK]" : "  [HATA]") << "  (gercek etikete gore)" << std::endl;  // [K2]
        std::cout << "  Duz metin uyumu : " << (agrees ? "[OK]" : "[FARKLI]") << std::endl;  // [K2]
        std::cout << "  Ornek suresi    : " << std::fixed << std::setprecision(2) << dt_infer << " ms" << std::endl;
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "  HESAPLAMA PROFILI  (" << n_samples << " ornek toplam)" << std::endl;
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
    std::cout << "    -- Sifreleme           : " << total_enc   << " ms" << std::endl;
    std::cout << "    -- EvalMult + Rescale  : " << total_mult  << " ms" << std::endl;
    std::cout << "    -- Rotasyon toplami    : " << total_rot   << " ms" << std::endl;
    std::cout << "    -- Bias ekleme         : " << total_bias  << " ms" << std::endl;
    std::cout << "    -- Level hizalama      : " << total_align << " ms" << std::endl;
    std::cout << "    -- EvalFuncBootstrap   : " << total_bs    << " ms" << std::endl;
    std::cout << "    -- Sifre cozme         : " << total_dec   << " ms" << std::endl;
    std::cout << "  --------------------------------" << std::endl;
    std::cout << "  Ornek basi ortalama      : " << (total_infer / n_samples) << " ms" << std::endl;
    std::cout << "  Bootstrap orani          : " << (100.0 * total_bs / total_infer) << " %" << std::endl;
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
