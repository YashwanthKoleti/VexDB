#pragma once
#include <iostream>
#include <bits/stdc++.h>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <unordered_map>
#include "types.h"
#include "index/index.h"
#include "collection.h"
using namespace std;
using ll = long long;

namespace vexdb {

class VexDb{
    private:
        string db_path_;
        unordered_map<string, unique_ptr<Collection>> collections_;

    public:
        VexDb(const string &path) : db_path_(path) {}

        Collection &create_collection(const string &name, Index* ind)
        {
            collections_[name] = unique_ptr<Collection>(new Collection(name, ind));
            return *collections_[name];
        }

        Collection &get_collection(const string &name)
        {
            return *collections_.at(name);
        }

        bool has_collection(const string &name) const
        {
            return collections_.find(name) != collections_.end();
        }

        void drop_collection(const string &name)
        {
            collections_.erase(name);
        }

        void flush()
        {
            for(auto &it: collections_)
            {
                it.second->clear_data();
            }
            collections_.clear();
        }

        void save(const string &path)
        {
            mkdir(path.c_str(), 0755);
            for(auto &it: collections_)
            {
                string file_path = path + "/" + it.first + ".bin";
                it.second->save(file_path);
            }
        }

        void save()
        {
            save(db_path_);
        }

        void load(const string &path)
        {
            for(auto &it: collections_)
            {
                string file_path = path + "/" + it.first + ".bin";
                it.second->load(file_path);
            }
        }

        void load()
        {
            load(db_path_);
        }
};

} // namespace vexdb