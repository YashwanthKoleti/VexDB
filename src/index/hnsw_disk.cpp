#include "../../include/vexdb/index/hnsw_index.h"
#include <fstream>
#include <string>
using namespace std;

void HNSW_index::save_node(ofstream &out, Node &node)
{
  write_data(out, node.id);
  write_data(out, node.neighbours.size());
  for(auto &it: node.neighbours)
  {
    write_data(out, it.size());
    for(auto &it2: it)
    {
      write_data(out, it2);
    }
  }
}

void HNSW_index::load_node(ifstream &in, Node &node)
{
  read_data(in, node.id);
  size_t neighbors_size = 0;
  read_data(in, neighbors_size);

  node.neighbours.resize(neighbors_size);
  for(auto &it: node.neighbours)
  {
    size_t size_v = 0;
    read_data(in, size_v);
    it.resize(size_v);
    for(auto &it2: it)
    {
      read_data(in, it2);
    }
  }
}

/*
int M_;
        int max_level;
        vector<int> max_connections;
        int entry_point_;
        vector<int> entry_points;

        float mL;
        int efConstruction_;
        int efSearch_;
        
        vector<VectorEntry> table_data;
        vector<Node> nodes;

        //id to index mapping
        unordered_map<ll, ll> id_to_index;
        vector<vector<ll>> graph;
        */

void HNSW_index::save(const string &filename){
  ofstream out(filename,ios::binary);
  write_data(out, M_);
  write_data(out, max_level);
  write_data(out, entry_point_);
  write_data(out, mL);
  write_data(out, efConstruction_);
  write_data(out, efSearch_);

  write_data(out,max_connections.size());
  for(auto &it: max_connections)
  {
    write_data(out, it);
  }

  
  write_data(out, entry_points.size());
  for(auto &it: entry_points)
  {
    write_data(out, it);
  }

  // vector<VectorEntry> table_data;
  write_data(out, table_data.size());
  for(auto &it: table_data)
  {
    write_data(out, it);
  }

  //vector<Node> nodes
  write_data(out, nodes.size());
  for(auto &it: nodes)
  {
    save_node(out, it);
  }

  //unordered_map<ll, ll> id_to_index;
  write_data(out, id_to_index.size());
  for(auto &it: id_to_index)
  {
    write_data(out, it.first);
    write_data(out, it.second);
  }

  //vector<vector<ll>> graph;
  write_data(out, graph.size());
  for(auto &it: graph)
  {
    write_data(out, it.size());
    for(auto &it2: it)
    {
      write_data(out, it2);
    }
  }

  out.close();
  
}

void HNSW_index::load(const string &filename)
{
    ifstream in(filename,ios::binary);
    read_data(in, M_);
    read_data(in, max_level);
    read_data(in, entry_point_);
    read_data(in, mL);
    read_data(in,efConstruction_);
    read_data(in, efSearch_);

    size_t max_connections_size = 0;
    read_data(in, max_connections_size);
    max_connections.resize(max_connections_size);
    for(auto &it: max_connections)
    {
        read_data(in, it);
    }

    size_t entry_points_size = 0;
    read_data(in, entry_points_size);
    entry_points.resize(entry_points_size);
    for(auto &it: entry_points)
    {
        read_data(in, it);
    }

    size_t table_data_size = 0;
    read_data(in, table_data_size);
    table_data.resize(table_data_size);
    for(auto &it: table_data)
    {
        read_data(in, it);
    }

    size_t nodes_size = 0;
    read_data(in, nodes_size);
    nodes.resize(nodes_size);
    for(auto &it: nodes)
    {
        load_node(in, it);
    }

    id_to_index.clear();
    size_t id_to_index_size = 0;
    read_data(in, id_to_index_size);
    for(size_t i = 0;i < id_to_index_size;i++)
    {
        ll s1, s2;
        read_data(in, s1);
        read_data(in, s2);
        id_to_index[s1] = s2;
    }

    size_t graph_size = 0;
    read_data(in, graph_size);
    graph.resize(graph_size);
    for(auto &it: graph)
    {
        size_t v_size = 0;
        read_data(in, v_size);
        it.resize(v_size);
        for(auto &it2: it)
        {
            read_data(in, it2);
        }
    }

    in.close();
}