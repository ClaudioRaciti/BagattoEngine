#include <algorithm>
#include <cstdint>
#include <array>

#define N_PIECES 6
#define N_SQUARES 64

#define INPUT_SIZE (2 * N_PIECES * N_SQUARES)
#define HIDDEN_SIZE 128
#define SCALE int32_t(400)
#define QA int16_t(255)
#define QB int16_t(64)



struct Accumulator{
    alignas(64) std::array<int16_t, HIDDEN_SIZE> weight;
};

struct Network {
    std::array<Accumulator, INPUT_SIZE> inputWeights;
    Accumulator inputBias;
    std::array<Accumulator, 2> outputWeights;
    int16_t outputBias;
};

class NNUE {
public:
    NNUE();
    ~NNUE() = default;

    int32_t evaluate(int tActiveColor) const;
    void addFeature(int tPiece, int tSquare, int tColor);
    void removeFeature(int tPiece, int tSquare, int tColor);

private:
    int32_t runInference(const Accumulator& us, const Accumulator& them) const;
    inline int32_t clippedReLU(int16_t val) const {return std::clamp(val, int16_t(0), QA);}

private:
    std::array<Accumulator, 2> mAccumulator;
    Network mNetwork;
};