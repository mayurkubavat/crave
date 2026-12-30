//****************************************************************************************
//	MIT License
//****************************************************************************************
//	Copyright (c) 2012-2020 University of Bremen, Germany. 
//  	Copyright (c) 2015-2020 DFKI GmbH Bremen, Germany.
//  	Copyright (c) 2020 Johannes Kepler University Linz, Austria.
//
//	Permission is hereby granted, free of charge, to any person obtaining a copy
//	of this software and associated documentation files (the "Software"), to deal
//	in the Software without restriction, including without limitation the rights
//	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//	copies of the Software, and to permit persons to whom the Software is
//	furnished to do so, subject to the following conditions:
//
//	The above copyright notice and this permission notice shall be included in all
//	copies or substantial portions of the Software.
//
//	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//	SOFTWARE.
//****************************************************************************************

#include "../crave/ir/ConstraintPartitioner.hpp"
#include "../crave/utils/Logging.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <unordered_map>
#include <utility>
#include <vector>

namespace crave {

void ConstraintPartitioner::reset() {
  constr_mngs_.clear();
  constraints_.clear();
  partitions_.clear();
  vec_constraints_.clear();
}

void ConstraintPartitioner::mergeConstraints(const ConstraintManager& mng) {
  LOG(INFO) << "Merge set " << mng.id_ << " with set(s)";
  for(unsigned id : constr_mngs_) { LOG(INFO) << " " << id; }
  constr_mngs_.insert(mng.id_);
  for(ConstraintPtr c : mng.constraints_) {
    if (c->isEnabled()) {
      if (c->isVectorConstraint())
        vec_constraints_.push_back(std::static_pointer_cast<UserVectorConstraint>(c));
      else
        constraints_.push_back(c);
    }
  }
}

void ConstraintPartitioner::partition(VariableContainer const* vcon) {
  if (!vcon) vcon = variable_container();
  if (!vcon->implicit_dist_references.empty() && !vcon->user_dist_references.empty()) {
    std::set<int> vars_with_user_dist;
    for (ConstraintPtr const& c : constraints_) {
      for (int id : c->support_vars_) {
        if (vcon->user_dist_references.count(id)) {
          auto it = vcon->dist_ref_to_var_map.find(id);
          if (it != vcon->dist_ref_to_var_map.end()) vars_with_user_dist.insert(it->second);
        }
      }
    }
    if (!vars_with_user_dist.empty()) {
      constraints_.remove_if([&](ConstraintPtr const& c) {
        for (int id : c->support_vars_) {
          if (vcon->implicit_dist_references.count(id)) {
            auto it = vcon->dist_ref_to_var_map.find(id);
            if (it != vcon->dist_ref_to_var_map.end() && vars_with_user_dist.count(it->second)) return true;
          }
        }
        return false;
      });
    }
  }
  std::vector<ConstraintPtr> cvec;
  cvec.reserve(constraints_.size());
  for (ConstraintPtr& c : constraints_) {
    cvec.push_back(std::move(c));
  }
  constraints_.clear();

  const std::size_t m = cvec.size();
  if (m > 0) {
    std::vector<std::size_t> parent(m);
    std::vector<unsigned char> rank(m, 0);
    std::iota(parent.begin(), parent.end(), static_cast<std::size_t>(0));

    auto find_root = [&parent](std::size_t x) -> std::size_t {
      std::size_t root = x;
      while (parent[root] != root) {
        root = parent[root];
      }
      while (parent[x] != root) {
        std::size_t next = parent[x];
        parent[x] = root;
        x = next;
      }
      return root;
    };

    auto unite = [&parent, &rank, &find_root](std::size_t a, std::size_t b) {
      std::size_t ra = find_root(a);
      std::size_t rb = find_root(b);
      if (ra == rb) return;
      if (rank[ra] < rank[rb]) {
        parent[ra] = rb;
      } else if (rank[ra] > rank[rb]) {
        parent[rb] = ra;
      } else {
        parent[rb] = ra;
        ++rank[ra];
      }
    };

    std::unordered_map<int, std::size_t> var_owner;
    for (std::size_t i = 0; i < m; ++i) {
      for (int vid : cvec[i]->support_vars_) {
        auto res = var_owner.emplace(vid, i);
        if (!res.second) {
          unite(i, res.first->second);
        }
      }
    }

    std::vector<std::size_t> root_to_bucket(m, m);
    std::vector<std::vector<ConstraintPtr>> buckets;
    for (std::size_t i = 0; i < m; ++i) {
      std::size_t r = find_root(i);
      std::size_t b = root_to_bucket[r];
      if (b == m) {
        b = buckets.size();
        root_to_bucket[r] = b;
        buckets.emplace_back();
      }
      buckets[b].push_back(std::move(cvec[i]));
    }

    partitions_.reserve(partitions_.size() + buckets.size());
    for (std::vector<ConstraintPtr>& bucket : buckets) {
      std::stable_sort(bucket.begin(), bucket.end(),
                       [](ConstraintPtr const& a, ConstraintPtr const& b) { return a->id() < b->id(); });
      partitions_.emplace_back();
      ConstraintPartition& cp = partitions_.back();
      for (ConstraintPtr& c : bucket) {
        cp.support_vars_.insert(c->support_vars_.begin(), c->support_vars_.end());
        // only add hard constraints to singleVariableConstraintMap
        if (!c->isSoft() && !c->isCover() && c->support_vars_.size() == 1) {
          int varID = *(c->support_vars_.begin());
          cp.singleVariableConstraintMap_[varID].push_back(c);
        }
        cp.constraints_.push_back(std::move(c));
      }
    }
  }
  LOG(INFO) << "Partition results of set(s)";
  for(unsigned id : constr_mngs_) { LOG(INFO) << " " << id; }
  LOG(INFO) << ": ";

  LOG(INFO) << "  " << vec_constraints_.size() << " vector constraint(s):";
  for(VectorConstraintPtr c : vec_constraints_) { LOG(INFO) << "   " << c->name(); }

  LOG(INFO) << "  " << partitions_.size() << " constraint partition(s):";
  unsigned cnt = 0;
  for(ConstraintPartition & cp : partitions_) { LOG(INFO) << "    #" << ++cnt << ": " << cp; }
}

std::vector<ConstraintPartition>& ConstraintPartitioner::getPartitions() { return partitions_; }

std::vector<ConstraintPartition> const& ConstraintPartitioner::getPartitions() const { return partitions_; }

std::vector<VectorConstraintPtr>& ConstraintPartitioner::getVectorConstraints() { return vec_constraints_; }

std::vector<VectorConstraintPtr> const& ConstraintPartitioner::getVectorConstraints() const { return vec_constraints_; }

void ConstraintPartitioner::maximizePartition(ConstraintPartition* cp, ConstraintList* lc) {
  ConstraintPtr c = lc->front();
  lc->pop_front();
  cp->support_vars_ = c->support_vars_;
  cp->add(c);
  while (true) {
    bool changed = false;
    ConstraintList::iterator ite = lc->begin();

    while (ite != lc->end()) {
      c = *ite;
      std::vector<int> v_intersection;
      std::set_intersection(cp->support_vars_.begin(), cp->support_vars_.end(), c->support_vars_.begin(),
                            c->support_vars_.end(), std::back_inserter(v_intersection));
      if (!v_intersection.empty()) {
        changed = true;
        cp->add(c);
        cp->support_vars_.insert(c->support_vars_.begin(), c->support_vars_.end());
        ite = lc->erase(ite);
      } else {
        ++ite;
      }
    }
    if (!changed) break;
  }
}
}
