#include <iostream>
#include <memory>
#include <algorithm>
#include <cassert>
#include <random>
#include <vector>
#include <chrono>
#include <omp.h>
#include <numeric>
#include <execution>
#include <immintrin.h> // For AVX intrinsics
#include <omp.h>

class Matrix {
public:
    struct Uninitialized {};

private:
    int rows;
    int cols;
    std::unique_ptr<float[]> data;

public:
    Matrix(int r, int c) : rows(r), cols(c), data(std::make_unique<float[]>(r * c)) {}
    // Initialize ctor
    Matrix(int r, int c, float initVal) : rows(r), cols(c), data(std::make_unique<float[]>(r * c)) {
        std::fill_n(data.get(), r * c, initVal);
    }
    Matrix(int r, int c, Uninitialized) : rows(r), cols(c), data(std::make_unique<float[]>(r * c)) {}
    // Matrix(const Matrix&) = delete; // Disable copy constructor
    // Matrix& operator=(const Matrix&) = delete;  // Disable copy assignment
    // Deep copy ctor
    Matrix(const Matrix& other) : rows(other.rows), cols(other.cols), data(std::make_unique<float[]>(other.rows * other.cols)) {
        std::copy_n(other.data.get(), other.rows * other.cols, data.get());
    }
    // Deep copy assignment
    Matrix& operator=(const Matrix& other) {
        if (this != &other) {
            rows = other.rows;
            cols = other.cols;
            data = std::make_unique<float[]>(other.rows * other.cols);
            std::copy_n(other.data.get(), other.rows * other.cols, data.get());
        }
        return *this;
    }

    Matrix(Matrix&&) noexcept = default; // Enable move constructor
    Matrix& operator=(Matrix&&) noexcept = default; // Enable move assignment

    ~Matrix() = default;

    float& operator()(int r, int c) {
        assert(r >= 0 && r < rows && c >= 0 && c < cols);
        return data[r * rows + c];
    }
    float operator()(int r, int c) const {
        assert(r >= 0 && r < rows && c >= 0 && c < cols);
        return data[r * rows + c];
    }

    // Getters
    inline int getRows() const { return rows; }
    inline int getCols() const { return cols; }
    // Direct raw pointer access
    inline float* getData() { return data.get(); }
    inline const float* getData() const { return data.get(); }

    void transpose() {
        assert(rows == cols); // Only square matrices can be transposed
        Matrix temp(cols, rows);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                // temp(c, r) = (*this)(r, c);
                std::swap((*this)(r, c), (*this)(c, r)); // In-place transpose
            }
        }
        *this = std::move(temp);
    }
};

void printMatrix(const Matrix& m) {
    for (int r = 0; r < m.getRows(); ++r) {
        for (int c = 0; c < m.getCols(); ++c) {
            std::cout << m(r, c) << " ";
        }
        std::cout << std::endl;
    }
}

template <typename InputIt>
void benchmarkSum(InputIt first, int rows, int cols) {
    auto start = std::chrono::high_resolution_clock::now();
    float sumOfElements = std::accumulate(first, std::next(first, (rows * cols)), 0.0f);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Time taken to sum elements of " << rows << "x" << cols << " matrix: " 
            << elapsed.count() << " seconds." << std::endl;
}

inline float dot_product_avx(const float* a, const float* b, int n) {
    __m256 acc = _mm256_setzero_ps();
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        __m256 va = _mm256_loadu_ps(a + i);
        __m256 vb = _mm256_loadu_ps(b + i);
        acc = _mm256_fmadd_ps(va, vb, acc);
    }
    float tmp[8];
    _mm256_storeu_ps(tmp, acc);
    float sum = tmp[0]+tmp[1]+tmp[2]+tmp[3]+tmp[4]+tmp[5]+tmp[6]+tmp[7];
    for (; i < n; ++i) sum += a[i]*b[i];
    return sum;
}

// ---------------- Benchmark Helper ----------------
template <typename Func>
void benchmark(const std::string& name, Func f) {
    auto start = std::chrono::high_resolution_clock::now();
    f();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << name << " took " << elapsed.count() << " seconds\n";
}

// ---------------- Baseline (no AVX, single-thread) ----------------
void conv2d_baseline(const Matrix& input, const Matrix& kernel, Matrix& output) {
    int inputRows = input.getRows();
    int inputCols = input.getCols();
    int kernelRows = kernel.getRows();
    int kernelCols = kernel.getCols();
    int outputRows = inputRows - kernelRows + 1;
    int outputCols = inputCols - kernelCols + 1;

    output = Matrix(outputRows, outputCols, Matrix::Uninitialized{});

    for (int i = 0; i < outputRows; ++i) {
        for (int j = 0; j < outputCols; ++j) {
            float sum = 0.0f;
            for (int kr = 0; kr < kernelRows; ++kr) {
                for (int kc = 0; kc < kernelCols; ++kc) {
                    sum += input(i + kr, j + kc) * kernel(kr, kc);
                }
            }
            output(i, j) = sum;
        }
    }
}

// ---------------- AVX single-thread ----------------
void conv2d_avx(const Matrix& input, const Matrix& kernel, Matrix& output) {
    int inputRows = input.getRows();
    int inputCols = input.getCols();
    int kernelRows = kernel.getRows();
    int kernelCols = kernel.getCols();

    // Calculate output dimensions (assuming no padding and stride of 1)
    int outputRows = inputRows - kernelRows + 1;
    int outputCols = inputCols - kernelCols + 1;

    assert(outputRows > 0 && outputCols > 0);

    // // Initialize output matrix with zeros
    // Matrix blank(outputRows, outputCols, 0.0f);
    // output = std::move(blank);

    // // Reallocate output (cleaner)
    // output = Matrix(outputRows, outputCols, 0.0f);

    // Avoid zero initialization
    output = Matrix(outputRows, outputCols, Matrix::Uninitialized{});

    // Perform convolution
    // for (int i = 0; i < outputRows; ++i) {
    //     for (int j = 0; j < outputCols; ++j) {
    //         float sum = 0.0f;
    //         for (int kr = 0; kr < kernelRows; ++kr) {
    //             for (int kc = 0; kc < kernelCols; ++kc) {
    //                 sum += input(i + kr, j + kc) * kernel(kr, kc);
    //             }
    //         }
    //         output(i, j) = sum;
    //     }
    // }

    # pragma omp parallel for
    for (int i = 0; i < outputRows; ++i) {
        for (int j = 0; j < outputCols; ++j) {
            float sum = 0.0f;

            #pragma omp simd reduction(+:sum)
            for (int kr = 0; kr < kernelRows; ++kr) {
                // Starting addresses for this row
                const float* inRow = input.getData() + (i + kr) * inputCols + j;
                const float* kRow  = kernel.getData() + kr * kernelCols;
                
                // Debug checks (only in debug mode)
                assert(inRow >= input.getData());
                assert(inRow + kernelCols <= input.getData() + inputRows * inputCols);
                assert(kRow  >= kernel.getData());
                assert(kRow  + kernelCols <= kernel.getData() + kernelRows * kernelCols);

                // Safe call to AVX dot product
                sum += dot_product_avx(inRow, kRow, kernelCols);
            }

            output(i, j) = sum;
        }
    }
}

// ---------------- AVX + Multithread (C++17 std::execution) ----------------
void conv2d_avx_exec(const Matrix& input, const Matrix& kernel, Matrix& output) {
    int inputRows = input.getRows();
    int inputCols = input.getCols();
    int kernelRows = kernel.getRows();
    int kernelCols = kernel.getCols();

    int outputRows = inputRows - kernelRows + 1;
    int outputCols = inputCols - kernelCols + 1;

    output = Matrix(outputRows, outputCols, Matrix::Uninitialized{});

    // Parallelize over output rows
    std::for_each(std::execution::par, 
                  output.getData(), output.getData() + outputRows * outputCols,
                  [&](float& outVal) {
        // Compute (i, j) index from pointer
        int idx = &outVal - output.getData();
        int i = idx / outputCols;
        int j = idx % outputCols;

        float sum = 0.0f;
        for (int kr = 0; kr < kernelRows; ++kr) {
            const float* inRow = input.getData() + (i + kr) * inputCols + j;
            const float* kRow  = kernel.getData() + kr * kernelCols;
            sum += dot_product_avx(inRow, kRow, kernelCols);
        }
        outVal = sum;
    });
}

// ---------------- AVX + Multithread (OpenMP) ----------------
void conv2d_avx_omp(const Matrix& input, const Matrix& kernel, Matrix& output) {
    int inputRows = input.getRows();
    int inputCols = input.getCols();
    int kernelRows = kernel.getRows();
    int kernelCols = kernel.getCols();

    int outputRows = inputRows - kernelRows + 1;
    int outputCols = inputCols - kernelCols + 1;

    output = Matrix(outputRows, outputCols, Matrix::Uninitialized{});

    #pragma omp parallel for schedule(static)
    for (int i = 0; i < outputRows; ++i) {
        for (int j = 0; j < outputCols; ++j) {
            float sum = 0.0f;
            for (int kr = 0; kr < kernelRows; ++kr) {
                const float* inRow = input.getData() + (i + kr) * inputCols + j;
                const float* kRow  = kernel.getData() + kr * kernelCols;
                sum += dot_product_avx(inRow, kRow, kernelCols);
            }
            output(i, j) = sum;
        }
    }
}

// ---------------- std::vector version (for comparison) ----------------
void conv2d_vec(const std::vector<std::vector<float>>& input,
                const std::vector<std::vector<float>>& kernel,
                std::vector<std::vector<float>>& output) {
    int inputRows = input.size();
    int inputCols = input[0].size();
    int kernelRows = kernel.size();
    int kernelCols = kernel[0].size();
    int outputRows = inputRows - kernelRows + 1;
    int outputCols = inputCols - kernelCols + 1;
    output.resize(outputRows, std::vector<float>(outputCols, 0.0f));

    for (int i = 0; i < outputRows; ++i) {
        for (int j = 0; j < outputCols; ++j) {
            float sum = 0.0f;
            for (int kr = 0; kr < kernelRows; ++kr) {
                for (int kc = 0; kc < kernelCols; ++kc) {
                    sum += input[i + kr][j + kc] * kernel[kr][kc];
                }
            }
            output[i][j] = sum;
        }
    }
}

// ---------------- Main Benchmark Runner ----------------
void benchmark_conv2d() {
    int rows = 1024, cols = 1024;
    int ksize = 5;

    // Random initialization
    std::mt19937 gen(42);
    std::uniform_real_distribution<float> dis(0.0f, 1.0f);

    Matrix input(rows, cols);
    Matrix kernel(ksize, ksize);
    Matrix output(1, 1);

    for (int i = 0; i < rows * cols; ++i) input.getData()[i] = dis(gen);
    for (int i = 0; i < ksize * ksize; ++i) kernel.getData()[i] = dis(gen);

    // Run benchmarks
    benchmark("Baseline (no SIMD, single-thread)", [&]() {
        conv2d_baseline(input, kernel, output);
    });

    benchmark("AVX (single-thread)", [&]() {
        conv2d_avx(input, kernel, output);
    });

    benchmark("AVX + OpenMP (multi-thread)", [&]() {
        conv2d_avx_omp(input, kernel, output);
    });

    benchmark("AVX + std::execution::par (multi-thread)", [&]() {
        conv2d_avx_exec(input, kernel, output);
    });
}

int main() {
    // Matrix m0(3, 3, 0.0f);
    // m0(0, 0) = 1.0f;
    // m0(1, 2) = 5.0f;
    // printMatrix(m0);
    // std::cout << "Element at (1,2): " << m0(1, 2) << std::endl;

    // Matrix m(2,2);
    // m(0,0) = 1; m(0,1) = 2;
    // m(1,0) = 3; m(1,1) = 4;
    // std::cout << "Original Matrix:" << std::endl;
    // printMatrix(m);
    // m.transpose();
    // // now m = [[1,3],[2,4]]
    // std::cout << "Transposed Matrix:" << std::endl;
    // printMatrix(m);

    // std::random_device rd;
    // std::mt19937 gen(rd());
    // std::uniform_real_distribution<float> dis(0.0, 10.0);
    // int largeRows = 1000, largeCols = 1000;
    // Matrix largeMat(largeRows, largeCols, dis(gen));

    // benchmarkSum(largeMat.getData(), largeRows, largeCols);

    // std::vector<std::vector<float>> largeVectorMat;
    // largeVectorMat.resize(largeRows, std::vector<float>(largeCols));
    // for (int i = 0; i < largeRows; ++i) {
    //     for (int j = 0; j < largeCols; ++j) {
    //         largeVectorMat[i][j] = dis(gen);
    //     }
    // }

    // auto start = std::chrono::high_resolution_clock::now();
    // float sumOfElements = 0.0f;
    // for (const auto& row : largeVectorMat) {
    //     sumOfElements += std::accumulate(row.begin(), row.end(), 0.0f);
    // }
    // auto end = std::chrono::high_resolution_clock::now();
    // std::chrono::duration<double> elapsed = end - start;
    // std::cout << "Time taken to sum elements of " << largeRows << "x" << largeCols << " matrix (std::vector): " 
    //         << elapsed.count() << " seconds." << std::endl;

    // Convolution test
    Matrix input(512, 512);
    Matrix kernel(5, 5);
    Matrix output(1, 1); // Placeholder, will be resized in conv2d

    auto start = std::chrono::high_resolution_clock::now();
    conv2d_avx(input, kernel, output);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Time taken for convolution (Matrix class): " << elapsed.count() << " seconds." << std::endl;

    std::vector<std::vector<float>> inputVec(512, std::vector<float>(512, 1.0f));
    std::vector<std::vector<float>> kernelVec(5, std::vector<float>(5, 1.0f));
    std::vector<std::vector<float>> outputVec;  // Placeholder, will be resized in conv2d_vec

    start = std::chrono::high_resolution_clock::now();
    conv2d_vec(inputVec, kernelVec, outputVec);
    end = std::chrono::high_resolution_clock::now();
    elapsed = end - start;
    std::cout << "Time taken for convolution (std::vector): " << elapsed.count() << " seconds." << std::endl;

    benchmark_conv2d();

    return 0;
}