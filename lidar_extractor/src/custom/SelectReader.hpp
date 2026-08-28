#ifndef FINALBOX_READER_HPP
#define FINALBOX_READER_HPP

#include "BaseRead.hpp"
#include <boost/range/combine.hpp>

using namespace std;

template <typename T>
class SelectReader : public BaseReader{
public:
    SelectReader(std::string file_name, const std::vector<int>& vaild_frames_idx){
        init(file_name, data);
        if(!file_open) return;
        std::map<unsigned long long, uint64_t> correct_id2lines{};
        auto iter_line = start_lines.begin();
        int i = 0;
        while(iter_line!=start_lines.end() && i < vaild_frames_idx.size() && i <start_lines.size()){
            correct_id2lines[vaild_frames_idx[i]] = iter_line->second;
            i++;
            iter_line++;
        }
        start_lines = correct_id2lines;
    }

    void readFrame(int run_times) {
        readFrameData(run_times, data);
    }

    T data;
};



#endif //FINALBOX_READER_HPP
