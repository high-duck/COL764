#include<iostream>
#include<sstream>
#include<fstream>
#include<map>
#include<vector>
#include<string>
#include<set>
#include<unordered_set>
#include<algorithm>
#include<filesystem>
#include<chrono>
#include<nlohmann/json.hpp>

using namespace std;
using chrono::high_resolution_clock;
using json = nlohmann::json;
namespace fs = filesystem;
typedef map<string, map<int , vector<u_char>>> compressed_index;
void save_index(map<string , map<string , set<int>>> *index , const string& index_dir);

void update(set<string> *vocab , map<string , map<string , set<int>>> *index , int& i , string& text , string& doc_id){
    string word = "";
    for(auto c: text){
        if(c < 0) continue;
        else if(c >= '0' && c <= '9') continue;
        else if(c == ' '){
            if(vocab->find(word) != vocab->end()) (*index)[word][doc_id].insert(i);
            word = "";
            i++;
            continue;
        }
        else if(c >= 'A' && c <= 'Z') word.push_back(c + 32);
        else word.push_back(c);
    }
    if(!word.empty() && vocab->find(word) != vocab->end()){
        (*index)[word][doc_id].insert(i);
        word = "";
        i++;
    }
}

void tokenise(json& j , set<string>* vocab , map<string , map<string , set<int>>> *index){
    string word;
    string doc_id = j["doc_id"];
    int i = 0;
    string& text = j["title"].get_ref<string&>();
    update(vocab , index , i , text , doc_id);
    text = j["doi"].get_ref<string&>();
    update(vocab , index , i , text , doc_id);
    text = j["date"].get_ref<string&>();
    update(vocab , index , i , text , doc_id);
    text = j["abstract"].get_ref<string&>();
    update(vocab , index , i , text , doc_id);
}

map<string , map<string , set<int>>>* build_index(const string& corpus , const string& vocab , const string& index_path){
    string line = "";
    set<string> *_vocab = new set<string>;
    map<string , map<string , set<int>>> *index = new map<string , map<string , set<int>>>;
    

    ifstream d(vocab);
    if(!d.is_open()) throw runtime_error("Unable to open vocab file\n");
    while(getline(d , line)) _vocab->insert(line);
    d.close();

    auto t1 = high_resolution_clock::now();
    for(auto& p: fs::directory_iterator(corpus)){
        string fpath = p.path();
        ifstream doc(fpath);
        if(!doc.is_open()) throw runtime_error("Unable to open corpus file\n");
        json j;
        while(getline(doc , line)){
            j = json::parse(line);
            tokenise(j , _vocab , index);
        }
        doc.close();
    }
    auto t2 = high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::seconds>(t2 - t1).count();
    printf("Indexing Complete in %ld seconds\n", duration);

    save_index(index , index_path);
    delete _vocab;
    return index;
}

string json_escape(const string &s) {
    string out;
    for (char c : s) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c; break;
        }
    }
    return out;
}

void save_index(map<string, map<string, set<int>>> *index, const string& index_dir) {
    if (!fs::exists(index_dir)) {
        fs::create_directories(index_dir);
    }
    string fpath = (fs::path(index_dir) / "index.json").string();
    
    ofstream out(fpath, ios::trunc);
    if (!out.is_open()) throw runtime_error("Unable to write index to disk\n");
    out << "{\n";
    for (auto it = index->begin(); it != index->end(); ++it) {
        out << "  \"" << json_escape(it->first) << "\": {\n";
        const auto &mp = it->second;
        for (auto jt = mp.begin(); jt != mp.end(); ++jt) {
            out << "    \"" << json_escape(jt->first) << "\": [";
            const auto &s = jt->second;
            for (auto sit = s.begin(); sit != s.end(); ++sit) {
                if (sit != s.begin()) out << ", ";
                out << *sit;
            }
            out << "]";
            if (next(jt) != mp.end()) out << ",";
            out << "\n";
        }
        out << "  }";
        if (next(it) != index->end()) out << ",";
        out << "\n";
    }
    out << "}\n";
    out.close();
    printf("Index saved to disk\n");
}

void compress_list(set<int>& p_list , vector<u_char>& compressed){
    int pos = 0;
    for(auto it = p_list.begin(); it != p_list.end(); it++){
        int gap = *it - pos;

        while(gap > 127){
            u_char r = gap & 127;     
            compressed.push_back(r);   
            gap >>= 7;
        }

        u_char c = gap;
        c |= 128;                      
        compressed.push_back(c);

        pos = *it;
    }
}

void compress_int(int i , vector<u_char>& compressed){
    while(i > 127){
        int r = i & 127;
        compressed.push_back(r);
        i >>= 7;
    }
    char c = i;
    c |= 128;
    compressed.push_back(c);
}

void save_compressed_index(compressed_index* index , const string& dir_path){
    
    if (!fs::exists(dir_path)) {
        fs::create_directories(dir_path);
    }
    string fpath = (fs::path(dir_path) / "compressed.bin").string();
    
    ofstream file(fpath , ios::binary);
    if(!file.is_open()) throw runtime_error("Unable to write compressed index\n");

    for(auto& term:(*index)){
        // first write string length.
        int term_len = term.first.length();
        file.write(reinterpret_cast<char*>(&term_len), sizeof(term_len));
        
        // write string
        file.write(term.first.data() , term.first.length());
        
        //write number of doc_ids / term.
        int docs = (*index)[term.first].size();
        file.write(reinterpret_cast<char*>(&docs), sizeof(docs));
        
        for(auto& p : (*index)[term.first]){
            int vsize = p.second.size();
            file.write(reinterpret_cast<char*>(&vsize), sizeof(vsize));
            file.write(reinterpret_cast<const char*>(p.second.data()), p.second.size());
        }
    }

    printf("Saved Compressed index to disk\n");
    file.close();
}

compressed_index* compress_index(map<string, map<string, set<int>>>* index) {
    auto t1 = high_resolution_clock::now();
    set<string> doc_ids;
    unordered_map<string , int>doc_pos;
    int j = 0;
    
    for (auto &term : *index) {
        for (auto &posting : term.second) {
            doc_ids.insert(posting.first);
        }
    }

    if(!fs::exists("./HelperFiles")) fs::create_directory("./HelperFiles");
    ofstream dout("./HelperFiles/doc_ids.txt", ios::trunc);
    for(auto& s:doc_ids){
        dout<<s<<"\n";
        doc_pos[s] = j;
        j++;
    }
    dout.close();
    
    compressed_index *C = new compressed_index;

    for (auto &term : *index) {
        vector<u_char> comp;
        int lpos = 0;
        for (auto &posting : term.second) {
            int gap = doc_pos[posting.first] - lpos;
            compress_int(gap , comp);
            compress_list(posting.second , comp);
            (*C)[term.first][doc_pos[posting.first]] = comp;
            lpos = doc_pos[posting.first];
            comp.clear();
        }
    }

    auto t2 = high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::seconds>(t2 - t1).count();
    printf("Compression Complete in %ld seconds\n", duration);

    delete index;
    return C;
}

int main(int chargc , char* argv[]){
    if(chargc != 5){
        cerr<<"Usage: ./build_index <CORPUS_DIR> <VOCAB_PATH> <INDEX_DIR> <COMPRESSED_DIR>\n";
        return 0;
    }
    string doc = argv[1];
    string vocab = argv[2];
    string save_dir = argv[3];
    string compressed = argv[4];
    
    auto index = build_index(doc , vocab , save_dir);
    compressed_index* p = compress_index(index);
    save_compressed_index(p , compressed);
    
    delete p;
    return 0;
}