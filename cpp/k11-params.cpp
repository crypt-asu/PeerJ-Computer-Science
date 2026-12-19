#include "openfhe.h"
#include <iostream>
using namespace lbcrypto;
static void report(uint32_t logN, SecurityLevel sl) {
    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetSecretKeyDist(SPARSE_TERNARY);
    parameters.SetSecurityLevel(sl);
    parameters.SetRingDim(1u << logN);
    parameters.SetNumLargeDigits(3);
    parameters.SetKeySwitchTechnique(HYBRID);
    parameters.SetScalingModSize(45);
    parameters.SetScalingTechnique(FIXEDMANUAL);
    parameters.SetFirstModSize(46);
    std::vector<uint32_t> lb = {4, 2};
    int bits = 5;
    usint depth = lb[0] + lb[1] + 1 + 5 + 4 + bits + 2;
    parameters.SetMultiplicativeDepth(depth);
    CryptoContext<DCRTPoly> cc = GenCryptoContext(parameters);
    cc->Enable(PKE); cc->Enable(KEYSWITCH); cc->Enable(LEVELEDSHE); cc->Enable(ADVANCEDSHE); cc->Enable(FHE); cc->Enable(FBTS);
    auto cp = std::dynamic_pointer_cast<CryptoParametersCKKSRNS>(cc->GetCryptoParameters());
    auto q = cp->GetElementParams();
    auto qp = cp->GetParamsQP();
    std::cout << "ring_dim=" << cc->GetRingDimension() << " security_level_param=" << sl
              << " depth=" << depth << " towers_Q=" << q->GetParams().size()
              << " log2Q_bits=" << q->GetModulus().GetMSB()
              << " towers_QP=" << qp->GetParams().size()
              << " log2QP_bits=" << qp->GetModulus().GetMSB()
              << " num_large_digits=" << cp->GetNumPartQ()
              << " secret_key_dist=" << cp->GetSecretKeyDist() << " (SPARSE_TERNARY=" << SPARSE_TERNARY << ")"
              << " std_dev=" << cp->GetDistributionParameter() << std::endl;
    std::cout << "tower bit sizes:";
    for (auto& t : q->GetParams()) std::cout << " " << t->GetModulus().GetMSB();
    std::cout << std::endl;
    std::cout << "QP extra tower bit sizes:";
    for (size_t i = q->GetParams().size(); i < qp->GetParams().size(); i++) std::cout << " " << qp->GetParams()[i]->GetModulus().GetMSB();
    std::cout << std::endl;
}
int main() {
    report(13, HEStd_NotSet);
    report(16, HEStd_128_classic);
    return 0;
}
