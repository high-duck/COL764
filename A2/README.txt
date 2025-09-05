1) Run build.sh
2) Run tokenize_corpus.sh 
3) Run build_index.sh
4) Run retrieval.sh

Each run creates HelperFiles folder which stores files necessary for retrieval.cpp and build_index.cpp.
Created files are stopwords.txt and doc_ids.txt
nlohmann-json is required for the program to work , and utf-8 encoding of files is supported.
Install nlohmann-json by "sudo apt install nlohmann-json3-dev"

Each run will write to files in truncate mode , i.e existing data will be lost.Only docids.txt is written in append mode.