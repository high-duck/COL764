#include<iostream>
#include<fstream>
#include<map>
#include<vector>
#include<string>
#include<set>
#include<unordered_set>
#include<algorithm>
#include<utility>
#include<chrono>
#include<filesystem>
#include<nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;
namespace fs = filesystem;
using chrono::high_resolution_clock;

unordered_map<string , unordered_map<string , vector<int>>>* idx;
unordered_map<string , int> operators;
unordered_map<string , int> docToId;
vector<string> id_doc;

void boolean_retrieve(string& output_path , vector<string>& query , string& qid);

void makeQuery(vector<string>& tokens , unordered_map<string , int>& operators , vector<string>& output){
    vector<string> stack;
    for(string& token : tokens){
        if(token == "("){
            stack.push_back(token);
        }
        else if(token == ")"){
            while(!stack.empty() && stack.back() != "("){
                output.push_back(stack.back());
                stack.pop_back();
            }
            stack.pop_back();
        }
        else if(operators.find(token) != operators.end()){
            while(!stack.empty() && operators.find(stack.back()) != operators.end() && operators[stack.back()] >= operators[token]){
                output.push_back(stack.back());
                stack.pop_back();
            }
            stack.push_back(token);
        }
        else{
            output.push_back(token);
        }
    }
    while(!stack.empty()){
        output.push_back(stack.back());
        stack.pop_back();
    }
}

int decode(const vector<u_char>& comp, int& j) {
    int value = 0;
    int shift = 0;
    unsigned char c;
    do{
        c = comp[j];
        value |= (c & 127) << shift;
        shift += 7;
        j++;
    }while(!(c & 128));
    return value;
}

unordered_map<string , unordered_map<string , vector<int>>>* decompress_idx(string& path){
    unordered_map<string , unordered_map<string , vector<int>>>* idx = new unordered_map<string , unordered_map<string , vector<int>>>;

    if(!fs::exists("./HelperFiles/doc_ids.txt")) throw runtime_error("doc_ids.txt file missing\n");
        
    ifstream docs("./HelperFiles/doc_ids.txt");
    string line;
    int i = 0;
    while(getline(docs , line)){
        id_doc.push_back(line);
        docToId[line] = i;
        i++;
    }
    docs.close();
    
    if(!fs::exists(path)) throw runtime_error("Compressed index directory does not exist\n");
    path = (fs::path(path) / "compressed.bin").string();

    ifstream file(path , ios::binary);
    if(!file.is_open()) throw runtime_error("Unable to open compressed index\n");
    
    while(file.peek() != EOF){
        int slen = 0;
        file.read(reinterpret_cast<char*>(&slen), sizeof(slen));
        string term(slen , ' ');
        file.read(&term[0] , slen);
        int ndocs = 0;
        file.read(reinterpret_cast<char*>(&ndocs), sizeof(ndocs));
        int dpos = 0;

        for(int i = 0;i < ndocs;i++){
            int vsize = 0;
            file.read(reinterpret_cast<char*>(&vsize), sizeof(vsize));
            vector<u_char> comp(vsize);
            file.read(reinterpret_cast<char*>(comp.data()), vsize);
            int j = 0;

            // decode doc gap
            int gap = decode(comp, j);
            dpos += gap;

            // decode posting list
            int p = 0;
            while(j < vsize){
                int lgap = decode(comp, j);
                p += lgap;
                (*idx)[term][id_doc[dpos]].push_back(p);
            }
        }
    }
    file.close();
    
    printf("Decompression Complete\n");
    return idx;
}
void tokenise(string& query, vector<string>& tokens, set<string>& stopwords) {
    
    string word;
    for (char c : query) {
        if (c < 0) continue;                 
        else if (c >= '0' && c <= '9') continue;
        else if (c == ' ') {
            if (word == "and" || word == "or" || word == "not") {
                for(auto &ch : word) ch = toupper(ch);
                tokens.push_back(word);
            } 
            else if (!word.empty() && stopwords.find(word) == stopwords.end()) tokens.push_back(word);
            word.clear();
        } 
        else if (c >= 'A' && c <= 'Z') word.push_back(c + 32); 
        else word.push_back(c);
    }
    if (!word.empty()) {
        if (word == "and" || word == "or" || word == "not") throw runtime_error("Query cannot end with operator\n"); 
        else if (stopwords.find(word) == stopwords.end()) tokens.push_back(word);
    }

}

bool isOperator(const string& w) {
    return (w == "AND" || w == "OR" || w == "NOT");
}

void insertAnd(const vector<string>& tokens , vector<string>& result) {
    for (size_t i = 0; i < tokens.size(); i++) {
        result.push_back(tokens[i]);
        if (i + 1 < tokens.size()) {
            string cur = tokens[i];
            string nxt = tokens[i + 1];

            bool curIsOperand = !isOperator(cur) && cur != "(" && cur != ")";
            bool nxtIsOperand = !isOperator(nxt) && nxt != "(" && nxt != ")";
            bool nxtIsNot = (nxt == "NOT");

            if ((curIsOperand && nxtIsOperand) || 
                (curIsOperand && nxt == "(")   || 
                (cur == ")" && nxtIsOperand)   || 
                (cur == ")" && nxt == "(")     ||
                (curIsOperand && nxtIsNot)     || 
                (cur == ")" && nxtIsNot)) {
                result.push_back("AND");
            }
        }
    }
}


void read_queries(string& query_path , string& output_path){
    set<string> stopwords;

    ifstream stp("./HelperFiles/stopwords.txt");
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
    
    json j;

    ifstream qf(query_path);
    string line;
    while(getline(qf , line)){
        j = json::parse(line);
        string query_id = j["query_id"];
        string query = j["title"].get_ref<string&>(); 
        vector<string> tokens;
        tokenise(query , tokens , stopwords);
        vector<string> processed;
        insertAnd(tokens , processed);
        vector<string> output;
        makeQuery(processed , operators , output);
        boolean_retrieve(output_path , output , query_id);
    }
    qf.close();

}

void boolean_retrieve(string& output_path , vector<string>& query , string& qid){
    vector<unordered_set<int>> stack;
    vector<string> postfix;

    for(auto& tok:query){
        if(tok == "AND" || tok == "OR" || tok == "NOT"){
            if(tok == "NOT"){
                auto a = std::move(stack.back());
                stack.pop_back();
                unordered_set<int> res;
                for(int i = 0;i < docToId.size();i++){
                    if(a.find(i) == a.end()) res.insert(i);
                }
                stack.push_back(res);
            }
            else{
                auto b = std::move(stack.back());
                stack.pop_back();
                auto a = std::move(stack.back());
                stack.pop_back();
                unordered_set<int> res;
                if(tok == "AND"){
                   if(a.size() < b.size()){
                       for(auto& x : a) if(b.find(x) != b.end()) res.insert(x);
                   }
                   else{
                       for(auto& x : b) if(a.find(x) != a.end()) res.insert(x);
                   }
                }
                else{
                    if(a.size() > b.size()){
                        res = std::move(a);
                        for(auto& x : b) res.insert(x);
                    }
                    else{
                        res = std::move(b);
                        for(auto& x : a) res.insert(x);
                    }
                }

                stack.push_back(res);
            }
        }
        else{
            unordered_set<int> s;
            if(idx->find(tok) != idx->end()){
                for(auto& p:(*idx)[tok]){
                    s.insert(docToId[p.first]);
                }
            }

            stack.push_back(s);
        }
    }

    if(!fs::exists(output_path)) fs::create_directories(output_path);
    string filepath = (fs::path(output_path) / "docids.txt").string();
    ofstream out(filepath , ios::app);
    if(!out.is_open()) cerr<<"Unable to open output file\n";
    
    if(stack.empty()) return;
    unordered_set<int> res = stack.back();

    if(stack.size() != 1) cerr<<"Error in query processing\n";
    stack.pop_back();

    vector<int> doc_ids(res.begin() , res.end());
    sort(doc_ids.begin() , doc_ids.end());
    int p = 1;
    for(auto& d:doc_ids){
        out<<qid<<"\t\t"<<id_doc[d]<<"\t\t"<<p<<"\t\t1\n";
        p++;
    }
    out.close();
}

int main(int argc , char* argv[]){
    if(argc != 4){
        cerr<<"Usage: ./a.out <COMPRESSED_DIR> <QUERY_FILE_PATH> <OUTPUT_DIR>\n";
        return 1;
    }
    string compressed_path = argv[1];
    string query_path = argv[2];
    string output_dir = argv[3];

    operators["NOT"] = 3;
    operators["AND"] = 2;
    operators["OR"] = 1;


    fs::path filepath = fs::path(output_dir) / "docids.txt";    
    if(fs::exists(filepath)) fs::remove(filepath);

    printf("Decompressing idx...\n");
    auto t1 = high_resolution_clock::now();
    idx = decompress_idx(compressed_path);
    auto t2 = high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::seconds>(t2 - t1).count();
    printf("Decompression Complete in %ld seconds\n", duration);

    printf("Processing Queries...\n");
    read_queries(query_path , output_dir);
    printf("All Queries Processed. Results saved to %s/docids.txt\n", output_dir.c_str());

    delete idx;
    return 0;
}