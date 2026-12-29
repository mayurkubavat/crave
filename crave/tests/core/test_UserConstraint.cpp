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

#include <boost/test/unit_test.hpp>

#include <chrono>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include <crave/ir/UserConstraint.hpp>
#include <crave/ir/UserExpression.hpp>
#include <crave/utils/Evaluator.hpp>
#include <crave/ir/visitor/ComplexityEstimationVisitor.hpp>

// using namespace std;
using namespace crave;

BOOST_FIXTURE_TEST_SUITE(UserConstraint, Context_Fixture)

BOOST_AUTO_TEST_CASE(constraint_partitioning) {
  randv<unsigned> a, b, c, d, e;
  ConstraintPartitioner cp;
  ConstraintManager cm1, cm2;
  Context ctx(variable_container());
  cm1.makeConstraint(a() > b(), &ctx);
  cm1.makeConstraint(c() > d(), &ctx);
  cm1.makeConstraint(e() > 1, &ctx);
  cm2.makeConstraint(a() != e(), &ctx);

  cp.reset();
  cp.mergeConstraints(cm1);
  cp.partition();
  BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 3);

  cp.reset();
  cp.mergeConstraints(cm1);
  cp.mergeConstraints(cm2);
  cp.partition();
  BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 2);
}

BOOST_AUTO_TEST_CASE(constraint_expression_mixing) {
  randv<unsigned> x, y, z, t;
  expression e1 = make_expression(x() + y());
  expression e2 = make_expression(z() + t() > 10);

  Evaluator evaluator;
  evaluator.assign(x(), 8);
  evaluator.assign(y(), 1);
  evaluator.assign(z(), 8);
  evaluator.assign(t(), 3);

  BOOST_REQUIRE(evaluator.evaluate((x() > z()) && (e1 <= 10) && e2));
  BOOST_REQUIRE(!evaluator.result<bool>());

  evaluator.assign(x(), 9);

  BOOST_REQUIRE(evaluator.evaluate((x() > z()) && (e1 + 1 <= 11) && e2));
  BOOST_REQUIRE(evaluator.result<bool>());

  BOOST_REQUIRE(evaluator.evaluate(e1 * e1));
  BOOST_REQUIRE_EQUAL(evaluator.result<unsigned>(), 100);
}

BOOST_AUTO_TEST_CASE(single_variable_constraint) {
  randv<unsigned> a, b, c, d;
  ConstraintPartitioner cp;
  ConstraintManager cm;
  Context ctx(variable_container());
  cm.makeConstraint(a() > 1, &ctx);
  cm.makeConstraint(a() < 2, &ctx);
  cm.makeConstraint((1 < b()) || (b() < 10), &ctx);
  cm.makeConstraint(c() + 5 > c() + 2 * c(), &ctx);
  cm.makeConstraint(a() + b() + c() > 0, &ctx);
  cm.makeConstraint(c() < d(), &ctx);
  cp.reset();
  cp.mergeConstraints(cm);
  cp.partition();
  BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 1);
  ConstraintPartition const& part = cp.getPartitions().at(0);
  BOOST_REQUIRE_EQUAL(part.singleVariableConstraintMap().size(), 3);
  BOOST_REQUIRE_EQUAL(part.singleVariableConstraintMap().at(a().id()).size(), 2);
  BOOST_REQUIRE_EQUAL(part.singleVariableConstraintMap().at(b().id()).size(), 1);
  BOOST_REQUIRE_EQUAL(part.singleVariableConstraintMap().at(c().id()).size(), 1);
}

BOOST_AUTO_TEST_CASE(ComplexityEstimationVisitorTest) {
  ComplexityEstimationVisitor visitor;
  crave::NodePtr v1r1(new crave::VariableExpr(1, 8, false));
  crave::NodePtr v1r2(new crave::VariableExpr(2, 8, false));
  crave::NodePtr v1r3(new crave::VariableExpr(3, 4, false));
  crave::NodePtr c4(new crave::Constant(4, 8, false));
  crave::NodePtr c10(new crave::Constant(10, 8, false));
  crave::NodePtr mulV1r1V1r2(new crave::MultipliesOpr(v1r1, v1r2));
  crave::NodePtr V1r3Minus(new crave::MinusOpr(v1r3, c4));
  crave::NodePtr mulV1r3Plus(new crave::PlusOpr(mulV1r1V1r2, V1r3Minus));
  crave::NodePtr equal(new crave::EqualOpr(mulV1r3Plus, c10));
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*v1r1), 8);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*v1r2), 8);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*v1r3), 4);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*c4), 0);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*c10), 0);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*mulV1r1V1r2), 128);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*V1r3Minus), 4);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*mulV1r3Plus), 132);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*equal), 132);

  // a multiplication with a constant is not simpler than the one with a variable of the same size
  crave::NodePtr mulV1r1C10(new crave::MultipliesOpr(v1r1, c10));
  crave::NodePtr mulC10V1r1(new crave::MultipliesOpr(c10, v1r1));
  crave::NodePtr modV1r1C10(new crave::ModuloOpr(v1r1, c10));
  crave::NodePtr mulC4C10(new crave::MultipliesOpr(c4, c10));
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*mulV1r1C10), 64);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*mulC10V1r1), 64);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*modV1r1C10), 64);
  BOOST_REQUIRE_EQUAL(visitor.getComplexityEstimation(*mulC4C10), 0);
}

BOOST_AUTO_TEST_CASE(constraint_partitioning_dsu_semantics) {
  VariableContainer local_vcon;
  Context ctx(&local_vcon);
  ConstraintManager cm;

  NodePtr v10(new VariableExpr(10, 32, false));
  NodePtr v11(new VariableExpr(11, 32, false));
  NodePtr v12(new VariableExpr(12, 32, false));
  NodePtr v20(new VariableExpr(20, 32, false));
  NodePtr c0(new Constant(0, 32, false));
  NodePtr c1(new Constant(1, 32, false));
  NodePtr c5(new Constant(5, 32, false));
  NodePtr c10(new Constant(10, 32, false));
  NodePtr c100(new Constant(100, 32, false));
  NodePtr ctrue(new Constant(true));

  // Component 1 starts here (first-appearance order), with out-of-order IDs and a late bridge.
  cm.makeConstraint("c1_edge1", 50, NodePtr(new LessOpr(v10, v11)), &ctx);
  // Component 2 (var 20)
  cm.makeConstraint("c2_high", 40, NodePtr(new GreaterOpr(v20, c1)), &ctx);
  // Empty-support singleton #1
  cm.makeConstraint("empty_1", 30, ctrue, &ctx);
  // Component 1 hard single-var, soft single-var, cover single-var, and late bridge v11 < v12
  cm.makeConstraint("c1_hard_single", 10, NodePtr(new GreaterOpr(v12, c0)), &ctx);
  cm.makeConstraint("c1_soft_single", 15, NodePtr(new LessOpr(v12, c100)), &ctx, true, false);
  cm.makeConstraint("c1_cover_single", 16, NodePtr(new EqualOpr(v12, c5)), &ctx, false, true);
  cm.makeConstraint("c1_bridge", 20, NodePtr(new LessOpr(v11, v12)), &ctx);
  // Empty-support singleton #2 (must NOT merge with empty_1 or any other partition)
  cm.makeConstraint("empty_2", 25, ctrue, &ctx);
  // Component 2 second hard single-var with lower ID
  cm.makeConstraint("c2_low", 5, NodePtr(new LessOpr(v20, c10)), &ctx);

  ConstraintPartitioner cp;
  cp.reset();
  cp.mergeConstraints(cm);
  cp.partition(&local_vcon);

  BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 4u);

  // Partition 0: Component 1 (vars 10, 11, 12), constraints sorted by id()
  {
    ConstraintPartition const& p0 = cp.getPartitions().at(0);
    std::vector<unsigned> ids;
    for (ConstraintPtr const& c : p0) ids.push_back(c->id());
    std::vector<unsigned> expected_ids = {10u, 15u, 16u, 20u, 50u};
    BOOST_REQUIRE_EQUAL_COLLECTIONS(ids.begin(), ids.end(), expected_ids.begin(), expected_ids.end());

    std::set<int> expected_vars = {10, 11, 12};
    BOOST_REQUIRE(p0.supportSet() == expected_vars);
    BOOST_REQUIRE_EQUAL(p0.singleVariableConstraintMap().size(), 1u);
    BOOST_REQUIRE_EQUAL(p0.singleVariableConstraintMap().at(12).size(), 1u);
    BOOST_REQUIRE_EQUAL(p0.singleVariableConstraintMap().at(12).front()->id(), 10u);
  }

  // Partition 1: Component 2 (var 20), constraints sorted by id()
  {
    ConstraintPartition const& p1 = cp.getPartitions().at(1);
    std::vector<unsigned> ids;
    for (ConstraintPtr const& c : p1) ids.push_back(c->id());
    std::vector<unsigned> expected_ids = {5u, 40u};
    BOOST_REQUIRE_EQUAL_COLLECTIONS(ids.begin(), ids.end(), expected_ids.begin(), expected_ids.end());

    std::set<int> expected_vars = {20};
    BOOST_REQUIRE(p1.supportSet() == expected_vars);
    BOOST_REQUIRE_EQUAL(p1.singleVariableConstraintMap().size(), 1u);
    ConstraintList const& sv = p1.singleVariableConstraintMap().at(20);
    BOOST_REQUIRE_EQUAL(sv.size(), 2u);
    BOOST_REQUIRE_EQUAL(sv.front()->id(), 5u);
    BOOST_REQUIRE_EQUAL(sv.back()->id(), 40u);
  }

  // Partition 2: empty-support singleton #1
  {
    ConstraintPartition const& p2 = cp.getPartitions().at(2);
    BOOST_REQUIRE_EQUAL(std::distance(p2.begin(), p2.end()), 1);
    BOOST_REQUIRE_EQUAL((*p2.begin())->id(), 30u);
    BOOST_REQUIRE(p2.supportSet().empty());
    BOOST_REQUIRE(p2.singleVariableConstraintMap().empty());
  }

  // Partition 3: empty-support singleton #2
  {
    ConstraintPartition const& p3 = cp.getPartitions().at(3);
    BOOST_REQUIRE_EQUAL(std::distance(p3.begin(), p3.end()), 1);
    BOOST_REQUIRE_EQUAL((*p3.begin())->id(), 25u);
    BOOST_REQUIRE(p3.supportSet().empty());
    BOOST_REQUIRE(p3.singleVariableConstraintMap().empty());
  }

  // Postcondition: constraints_ was cleared by partition(), so re-calling partition() is a no-op.
  cp.partition(&local_vcon);
  BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 4u);
}

BOOST_AUTO_TEST_CASE(constraint_partitioning_reverse_chain) {
  VariableContainer local_vcon;
  Context ctx(&local_vcon);
  ConstraintManager cm;

  const unsigned kChainLen = 50;
  std::vector<NodePtr> vars;
  vars.reserve(kChainLen + 1);
  for (unsigned i = 0; i <= kChainLen; ++i) {
    vars.push_back(NodePtr(new VariableExpr(100 + i, 32, false)));
  }

  // Insert first link, then remaining links in reverse order with descending IDs.
  cm.makeConstraint("link_0", 1000, NodePtr(new LessOpr(vars[0], vars[1])), &ctx);
  for (unsigned i = kChainLen - 1; i >= 1; --i) {
    cm.makeConstraint("link_" + std::to_string(i), static_cast<int>(1000 - (kChainLen - i)),
                      NodePtr(new LessOpr(vars[i], vars[i + 1])), &ctx);
  }

  ConstraintPartitioner cp;
  cp.reset();
  cp.mergeConstraints(cm);
  cp.partition(&local_vcon);

  BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 1u);
  ConstraintPartition const& part = cp.getPartitions().at(0);
  BOOST_REQUIRE_EQUAL(static_cast<unsigned>(std::distance(part.begin(), part.end())), kChainLen);
  BOOST_REQUIRE_EQUAL(part.supportSet().size(), kChainLen + 1);
  BOOST_REQUIRE(part.singleVariableConstraintMap().empty());

  unsigned prev_id = 0;
  for (ConstraintPtr const& c : part) {
    BOOST_REQUIRE_GT(c->id(), prev_id);
    prev_id = c->id();
  }
}

BOOST_AUTO_TEST_CASE(constraint_partitioning_scale) {
  VariableContainer local_vcon;
  Context ctx(&local_vcon);

  // 1. 4,000 disjoint single-variable constraints
  {
    const unsigned kDisjointCount = 4000;
    ConstraintManager cm;
    NodePtr c0(new Constant(0, 32, false));
    for (unsigned i = 0; i < kDisjointCount; ++i) {
      NodePtr v(new VariableExpr(i + 1, 32, false));
      cm.makeConstraint("disjoint_" + std::to_string(i), static_cast<int>(i + 1),
                        NodePtr(new GreaterOpr(v, c0)), &ctx);
    }

    ConstraintPartitioner cp;
    cp.reset();
    cp.mergeConstraints(cm);

    auto t0 = std::chrono::steady_clock::now();
    cp.partition(&local_vcon);
    auto t1 = std::chrono::steady_clock::now();
    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    BOOST_REQUIRE_LT(elapsed_ms, 1000);
    BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), kDisjointCount);
    for (unsigned i = 0; i < kDisjointCount; ++i) {
      ConstraintPartition const& part = cp.getPartitions().at(i);
      int vid = static_cast<int>(i + 1);
      BOOST_REQUIRE_EQUAL(std::distance(part.begin(), part.end()), 1);
      BOOST_REQUIRE_EQUAL(part.supportSet().size(), 1u);
      BOOST_REQUIRE(part.containsVar(vid));
      BOOST_REQUIRE_EQUAL(part.singleVariableConstraintMap().size(), 1u);
      BOOST_REQUIRE_EQUAL(part.singleVariableConstraintMap().at(vid).size(), 1u);
    }
  }

  // 2. 2,000-link reverse-ordered chain
  {
    const unsigned kChainCount = 2000;
    ConstraintManager cm;
    std::vector<NodePtr> vars;
    vars.reserve(kChainCount + 1);
    for (unsigned i = 0; i <= kChainCount; ++i) {
      vars.push_back(NodePtr(new VariableExpr(10000 + i, 32, false)));
    }

    cm.makeConstraint("chain_0", static_cast<int>(kChainCount + 1),
                      NodePtr(new LessOpr(vars[0], vars[1])), &ctx);
    for (unsigned i = kChainCount - 1; i >= 1; --i) {
      cm.makeConstraint("chain_" + std::to_string(i), static_cast<int>(i + 1),
                        NodePtr(new LessOpr(vars[i], vars[i + 1])), &ctx);
    }

    ConstraintPartitioner cp;
    cp.reset();
    cp.mergeConstraints(cm);

    auto t0 = std::chrono::steady_clock::now();
    cp.partition(&local_vcon);
    auto t1 = std::chrono::steady_clock::now();
    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    BOOST_REQUIRE_LT(elapsed_ms, 1000);
    BOOST_REQUIRE_EQUAL(cp.getPartitions().size(), 1u);
    ConstraintPartition const& part = cp.getPartitions().at(0);
    BOOST_REQUIRE_EQUAL(static_cast<unsigned>(std::distance(part.begin(), part.end())), kChainCount);
    BOOST_REQUIRE_EQUAL(part.supportSet().size(), kChainCount + 1);

    unsigned prev_id = 0;
    for (ConstraintPtr const& c : part) {
      BOOST_REQUIRE_GT(c->id(), prev_id);
      prev_id = c->id();
    }
  }
}

BOOST_AUTO_TEST_SUITE_END()  // Syntax

//  vim: ft=cpp:ts=2:sw=2:expandtab
