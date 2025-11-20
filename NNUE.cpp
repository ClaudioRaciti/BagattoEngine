#include "NNUE.hpp"
#include "notation.hpp"
#include <cstdint>
#include <iostream>
#include <fstream>
#include <stdexcept>

NNUE::NNUE()
{   
    std::ifstream file(BIN_PATH, std::ios::binary);

    if(!file.is_open())
    {
        throw std::runtime_error("Could not open file: " BIN_PATH);
    }

    file.seekg(0, std::ios::end); // Move to the end
    std::streampos fileSize = file.tellg(); // Get size
    file.seekg(0, std::ios::beg); // Return to beginning

    if(fileSize != sizeof(Network))
    {
        throw std::runtime_error("Binaries size doesn't match with Network struct");
    }

    if (file.read(reinterpret_cast<char*>(&mNetwork), sizeof(Network))) 
    {
        throw std::runtime_error("Could not load binaries into NNUE");
    }
}

void NNUE::addFeature(int tPiece, int tSquare, int tColor)
{
    const int pieceIndex = tPiece * N_SQUARES + tSquare;

    auto addTo = [] (Accumulator& acc, Accumulator& feature)
    {
        for (int i = 0; i < HIDDEN_SIZE; i++) acc.weight[i] += feature.weight[i];
    };

    if(tColor == white)
    {
        addTo(mAccumulator[white], mNetwork.inputWeights[pieceIndex]);
        addTo(mAccumulator[black], mNetwork.inputWeights[N_PIECES * N_SQUARES + pieceIndex]);
    }
    else 
    {
        addTo(mAccumulator[black], mNetwork.inputWeights[pieceIndex]);
        addTo(mAccumulator[white], mNetwork.inputWeights[N_PIECES * N_SQUARES + pieceIndex]);
    }
}

void NNUE::removeFeature(int tPiece, int tSquare, int tColor)
{
    const int pieceIndex = tPiece * N_SQUARES + tSquare;

    auto removeFrom = [] (Accumulator& acc, Accumulator& feature)
    {
        for (int i = 0; i < HIDDEN_SIZE; i++) acc.weight[i] -= feature.weight[i];
    };

    if(tColor == white)
    {
        removeFrom(mAccumulator[white], mNetwork.inputWeights[pieceIndex]);
        removeFrom(mAccumulator[black], mNetwork.inputWeights[N_PIECES * N_SQUARES + pieceIndex]);
    }
    else 
    {
        removeFrom(mAccumulator[black], mNetwork.inputWeights[pieceIndex]);
        removeFrom(mAccumulator[white], mNetwork.inputWeights[N_PIECES * N_SQUARES + pieceIndex]);
    }
}

int32_t NNUE::evaluate(int tActiveColor) const
{
    return runInference(mAccumulator[tActiveColor], mAccumulator[1 - tActiveColor]);
}

int32_t NNUE::runInference(const Accumulator& us, const Accumulator& them) const
{
    int32_t res = mNetwork.outputBias;

    for (int i = 0; i < HIDDEN_SIZE; i++)
    {
        res += clippedReLU(us.weight[i]) * mNetwork.outputWeights[0].weight[i];
        res += clippedReLU(them.weight[i]) * mNetwork.outputWeights[1].weight[i];
    }

    res *= SCALE;
    res /= QA * QB;
    
    return res;
}