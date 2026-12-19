#include "openfhe.h"
#include <complex>
#include <iostream>
#include <iomanip>
#include <vector>
using namespace lbcrypto;

// K16: LUT boundary sweep. Same cryptographic parameters as the five-sample C++ runs (n=2^13, HEStd_NotSet).
int main() {
    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetSecretKeyDist(SPARSE_TERNARY);
    parameters.SetSecurityLevel(HEStd_NotSet);
    parameters.SetRingDim(1 << 13);
    parameters.SetNumLargeDigits(3);
    parameters.SetKeySwitchTechnique(HYBRID);
    parameters.SetScalingModSize(45);
    parameters.SetScalingTechnique(FIXEDMANUAL);
    parameters.SetFirstModSize(46);
    std::vector<uint32_t> levelBudget = {4, 2};
    std::vector<uint32_t> bsgsDim     = {0, 0};
    int bits = 5, p = 32;
    usint depth = levelBudget[0] + levelBudget[1] + 1 + 5 + 4 + bits + 2;
    parameters.SetMultiplicativeDepth(depth);
    CryptoContext<DCRTPoly> cc = GenCryptoContext(parameters);
    cc->Enable(PKE); cc->Enable(KEYSWITCH); cc->Enable(LEVELEDSHE);
    cc->Enable(ADVANCEDSHE); cc->Enable(FHE); cc->Enable(FBTS);
    int numSlots = cc->GetRingDimension() / 2;
    cc->EvalFuncBootstrapSetup(levelBudget, bsgsDim, numSlots, bits);
    auto kp = cc->KeyGen();
    cc->EvalMultKeyGen(kp.secretKey);
    cc->EvalBootstrapKeyGen(kp.secretKey, numSlots);
    auto f_lut = [](double x) -> double { return (x < 16.0) ? 1.0 : 0.0; };
    usint targetLevel = depth - levelBudget[1];

    // logit grid: z = k/20 for k in [-340, 340]  (z in [-17, 17], step 0.05) -> 681 values
    std::vector<double> z;
    for (int k = -340; k <= 340; k++) z.push_back(k / 20.0);
    std::vector<std::complex<double>> v(numSlots, 0);
    for (size_t i = 0; i < z.size(); i++) v[i] = {z[i], 0.0};
    Plaintext pt = cc->MakeCKKSPackedPlaintext(v, 1, depth - levelBudget[1], nullptr, numSlots);
    auto ct = cc->Encrypt(kp.publicKey, pt);
    std::cout << "ring_dim=" << cc->GetRingDimension() << " slots=" << numSlots << " depth=" << depth
              << " level_in=" << ct->GetLevel() << " targetLevel=" << targetLevel << " n_logits=" << z.size() << std::endl;
    auto res = cc->EvalFuncBootstrap(ct, f_lut, p, 1);
    Plaintext out;
    cc->Decrypt(kp.secretKey, res, &out);
    out->SetLength(z.size());
    auto vals = out->GetCKKSPackedValue();
    std::cout << "level_out=" << res->GetLevel() << std::endl;
    std::cout << "SWEEP_BEGIN z fhe_val h_z lut_z" << std::endl;
    for (size_t i = 0; i < z.size(); i++) {
        double zz = z[i];
        int h = (zz > 0.0) ? 1 : 0;
        std::cout << std::fixed << std::setprecision(2) << zz << " " << std::setprecision(6) << vals[i].real()
                  << " " << h << std::endl;
    }
    std::cout << "SWEEP_END" << std::endl;
    return 0;
}
