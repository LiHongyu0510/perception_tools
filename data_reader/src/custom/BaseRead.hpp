#ifndef BASE_READ_HPP
#define BASE_READ_HPP

#include <map>
#include <vector>
#include "opencv2/opencv.hpp"
#include "boost/archive/binary_iarchive.hpp"
#include <fstream>

#define toStr(name) #name


class BaseReader{
public:
    BaseReader(){}
    virtual ~BaseReader(){}

    virtual void readFrame(int run_times)=0;

    template<class T>
    int readArg(std::ifstream& ifs, T& t)
    {
    //    std::cout<<typeid(t).name()<<std::endl;
        boost::archive::binary_iarchive ia(ifs);
        ia >> t;
        return 0;
    }

    template<class T>
    int resetArg(T& t)
    {
        memset(&t, 0, sizeof(t));
        return 0;
    }

    template <class ...Args>
    bool readData(std::ifstream& file, uint64_t& strat_pos, uint64_t& end_pos,
                unsigned long long &frame_idx, Args&... args){
        try {
            // cout << "0 strat_pos:" << strat_pos << endl;
            file.seekg(strat_pos);
            boost::archive::binary_iarchive ia(file);
            unsigned long long frame_idx_temp = 0;
            if (is_load_frame_id){
                ia >> frame_idx_temp;
            }
            int arr[] = { readArg(file, args)... };
            end_pos = file.tellg();
            frame_idx = (is_load_frame_id) ? frame_idx_temp : (frame_idx + 1);
            return true;
        }
        catch (...)
        {
            try {
                // cout << "1 strat_pos:" << strat_pos << endl;
                file.seekg(strat_pos);
                if(strat_pos != 0) frame_idx +=1;
                int arr[] = { readArg(file, args)... };
                end_pos = file.tellg();
                return true;
            } catch (boost::archive::archive_exception i) {
                if(strat_pos == 0) cout<<"提示,已到文件末尾未取得数据，请检查是否同时读取同一文件"<<endl;
                return false;
            }
            catch (...)
            {
                cout<<"提示, 记录数据与解析数据类型或数目不同，请检查"<<endl;
                return false;
            }
        }

    };

    template <class ...Args>
    void init(std::string file_name, Args&... args){
//         if(!QFile::exists(file_name)) {
// //            QMessageBox::information(NULL, "提示", file_name + "is not exists!");
//             return;
//         }
        file_.open(file_name, ios::in | ios::binary);
        readLines(args...);
        if(start_lines.size()>0) file_open = true;
    }

    template <class ...Args>
    void readFrameData(unsigned long long frame_id,Args&... args){
        int arr[] = { resetArg(args)... };
        if(start_lines.count(frame_id) == 0) return;
        uint64_t read_frame_head = start_lines[frame_id];
        uint64_t end_pos = 0;
        readData(file_,read_frame_head, end_pos, frame_idx_,args...);
    }

    template <class ...Args>
    void readLines(Args&... args){
        uint64_t end_pos = 0;
        while(readData(file_,start_pose, end_pos, frame_idx_,args...)){
            start_lines[frame_idx_] = start_pose;
            start_pose = end_pos;
        }
//        start_lines.pop_back();
        int kk = 0;
    }
    bool file_open = false;
    std::ifstream file_;
    uint64_t start_pose = 0;
    std::map<unsigned long long, uint64_t> start_lines;//id,start line
    unsigned long long frame_idx_ = 0;
    bool is_load_frame_id = false;
};

// template <typename T>
// static QVector<VisItem> readCustomDataFrame(int run_times, vector<BaseReader*>& custom_readers, PlaybackObstacles &playback_data){
//     QVector<VisItem> visitems;
//     for(int i=0; i<custom_readers.size(); i++){
//         visitems.append(custom_readers[i]->readFrame(run_times));
//         if(i == 0){
//             playback_data = dynamic_cast<T *>(&(*custom_readers[i]))->playback_data;
//         }
//     }
//     return visitems;
// }

// template <typename T>
// static void addCustomReader(QString dir, QString suffix, vector<BaseReader*>& custom_readers, QStringList &vis_items_name){
//     BaseReader* reader = new T(dir, suffix);
// //    unique_ptr<BaseReader> cvc_reder = make_unique<ExampleReader>(dir);
//     if(reader->file_open) {
//         custom_readers.push_back(std::move(reader));
//         for(QString name : reader->vis_name) vis_items_name.push_back(name);
//     }
// }

#endif //BASE_READ_HPP
