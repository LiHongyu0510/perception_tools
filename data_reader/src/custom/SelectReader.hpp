#ifndef FINALBOX_READER_HPP
#define FINALBOX_READER_HPP

#include "BaseRead.hpp"
#include <boost/range/combine.hpp>

using namespace std;

template <typename T>
class SelectReader : public BaseReader{
public:
    SelectReader(std::string file_name, std::vector<int>& vaild_frames_idx){
        init(file_name, data);
        if(!file_open) return;
        std::map<unsigned long long, uint64_t> correct_id2lines{};
        auto iter_line = start_lines.begin();
        int i = 0;
        int first_num = vaild_frames_idx.size();
        while(iter_line!=start_lines.end() && i <start_lines.size()){
            int index = i + first_num;
            vaild_frames_idx.push_back(index);
            correct_id2lines[i] = iter_line->second;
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
