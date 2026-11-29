#ifndef FERBER_QUEUE_H
#define FERBER_QUEUE_H

#include <vector>
#include <stdint.h>

// 定义环形队列类
class CircularQueue {
private:
    std::vector<int> total_bits;  // 每一个元素，都保存某一次一帧数据所有bit位总数
    std::vector<int> error_bits;  // 每一个元素，都保存某一次一帧数据错误bit位总数

    std::vector<int> error_frames; // 每一个元素，记录某一帧数据是否位错误报文，如果0表示帧错误，1表示帧正确

    std::size_t queue_size;
    std::size_t cursor;

public:
    CircularQueue(std::size_t size) : queue_size(size), cursor(0) {

        total_bits.resize(size); // 初始化队列大小
        error_bits.resize(size);
        error_frames.resize(size);

        std::fill(error_bits.begin(), error_bits.end(), 0);
        std::fill(total_bits.begin(), total_bits.end(), 0);
        std::fill(error_frames.begin(), error_frames.end(), 0);

    }
    void enqueue(const std::vector<int>& dec_bits, const std::vector<int>& ref_bits, uint32_t ivaliedlen) {

#if 0
        auto sz_dec_bits = dec_bits.size();
        auto sz_ref_bits = ref_bits.size();
        auto sz_min_bits = sz_dec_bits < sz_ref_bits ? sz_dec_bits : sz_ref_bits;

        // 记录下来所有的bit错误数量
        auto n_diff_bits = 0;
        for (auto ibit = 0; ibit < sz_min_bits; ++ibit) {
            n_diff_bits += (dec_bits.at(ibit) != ref_bits.at(ibit) ? 1 : 0);
        }

        total_bits[cursor] = sz_min_bits;
        error_bits[cursor] = n_diff_bits;

        if (n_diff_bits != 0) {
            // 有一个bit不对，就说明报文错误了，此时当前cursor下的错误报文增加1
            error_frames[cursor] = 1;
        } else {
            error_frames[cursor] = 0;
        }

        cursor++;
        if (cursor >= queue_size) {
            cursor = cursor % queue_size;
        }
#else
        auto sz_min_bits = ivaliedlen;
        auto sz_dec_bits = dec_bits.size();
        auto sz_ref_bits = ref_bits.size();
        if(sz_min_bits <= sz_dec_bits && sz_min_bits <= sz_ref_bits)
        {

            // 记录下来所有的bit错误数量
            auto n_diff_bits = 0;
            for (auto ibit = 0; ibit < sz_min_bits; ++ibit) {
                n_diff_bits += (dec_bits.at(ibit) != ref_bits.at(ibit) ? 1 : 0);
            }

            total_bits[cursor] = sz_min_bits;
            error_bits[cursor] = n_diff_bits;

            if (n_diff_bits != 0) {
                // 有一个bit不对，就说明报文错误了，此时当前cursor下的错误报文增加1
                error_frames[cursor] = 1;
            } else {
                error_frames[cursor] = 0;
            }

            cursor++;
            if (cursor >= queue_size) {
                cursor = cursor % queue_size;
            }
        }

#endif

    }

    double compute_ber() {

        auto e = 0;
        auto t = 0;
        for (auto ibit = 0; ibit < queue_size; ++ibit) {
            e += error_bits.at(ibit);
            t += total_bits.at(ibit);
        }
        if (t == 0) {
            t = 1;
        }
        return static_cast<double>((double)e / (double)t);
    }

    double compute_fer() {
        if (queue_size == 0) {
            return 0.0;
        }
        auto e = 0;
        for (auto ief = 0; ief < queue_size; ++ief) {
            const auto& ef = error_frames.at(ief);
            // 遍历队列所有元素，如果计数错误帧，错误帧数+1，全部帧数就是队列数
            e += (ef == 1 ? 1 : 0);
        }
        return static_cast<double>((double)e / (double)queue_size);
    }


};

#endif // FERBER_QUEUE_H
