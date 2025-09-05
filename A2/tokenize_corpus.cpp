#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <map>
#include <set>
#include <nlohmann/json.hpp>
#include <filesystem>

using namespace std;
namespace fs = filesystem;
using json = nlohmann::json;


void tokenise(json& j , set<string>& stopwords , set<string>* vocab){
    for(auto &p : j.items()){
        if(p.key() == "doc_id") continue;
        if (!p.value().is_string()) continue;
        string& text = p.value().get_ref<string&>();
        string word;

        for(char c: text){
            if(c < 0) continue;
            else if(c >= '0' && c <= '9') continue;
            else if(c == ' '){
                if(!word.empty() && stopwords.find(word) == stopwords.end()) {
                    (*vocab).insert(word);
                }
                word.clear();
                continue;
            }
            else if(c >= 'A' && c <= 'Z') word.push_back(c + 32);
            else word.push_back(c);
        }
        if(!word.empty() && stopwords.find(word) == stopwords.end()){
            (*vocab).insert(word);
            word = "";
        }
    }
}

void build_vocab(const string& corpus_path , const string& stopword_path , string& vocab_dir){
    set<string> stopwords;
    set<string>* vocab = new set<string>;
    ifstream stp(stopword_path);
    string l;
    char c;
    while(stp.get(c)){
        if(c == '\n' || c == '\r'){
            if(!l.empty()) stopwords.insert(l);
            l = "";
        }
        else l.push_back(c);
    }
    if(!l.empty()) stopwords.insert(l);
    stp.close();
    
    for(auto& p: fs::directory_iterator(corpus_path)){
        string corpus = p.path();
        ifstream doc(corpus);
        if(!doc.is_open()) cerr<<"Unable to open file\n";
        
        json j;
        string document = "";
        while(getline(doc , document)){
            j = json::parse(document);
            tokenise(j , stopwords , vocab);
        }
        doc.close();
        printf("Processed %s\n", corpus.c_str() );
    }
    
    if(!fs::exists(vocab_dir)) fs::create_directories(vocab_dir);
    string vocab_file = (fs::path(vocab_dir) / "vocab.txt").string();

    ofstream fout(vocab_file);
    for (const auto& w : *vocab) {
        fout << w << "\n";
    }
    fout.close();

    if(!fs::exists("./HelperFiles")) fs::create_directories("./HelperFiles");
    ofstream stpout("./HelperFiles/stopwords.txt", ios::trunc);
    for (const auto& w : stopwords) {
        stpout << w << "\n";
    }
    stpout.close();

    delete vocab;
    printf("Vocab saved to disk\n");
}

int main(int chargc , char* argv[]){
    if(chargc != 4){
        cerr<<"Usage: ./build_vocab <CORPUS_DIR> <STOPWORD_PATH> <VOCAB_PATH>\n";
        return 0;
    }
    string doc = argv[1];
    string stopwords = argv[2];
    string vocab = argv[3]; 
    
    
    build_vocab(doc , stopwords , vocab);

    return 0;
}   