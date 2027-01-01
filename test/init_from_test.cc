#include "gtest/gtest.h"

#include <memory>
#include <mutex>
#include <tuple>

#include "utl/init_from.h"

struct a {
  int& i_;
  float& j_;
  int& k_;
};

struct b {
  double z_;
  std::unique_ptr<float> x_;
  int y_;
};

#ifndef _MSC_VER  // This use case does not work with MSVC
TEST(init_from, init_from) {
  struct test {};

  struct a {
    int& i_;
    float& j_;
    int& k_;
    test* str_;
  };

  struct b {
    double z_;
    std::unique_ptr<float> x_;
    int y_;
    std::unique_ptr<test> str_;
  };

  auto src = b{0.0, std::make_unique<float>(10.0F), 42, nullptr};
  auto tgt = utl::init_from<a>(src);
  ASSERT_TRUE(tgt.has_value());

  EXPECT_EQ(42, tgt->i_);
  EXPECT_EQ(10.0F, tgt->j_);
  EXPECT_EQ(42, tgt->k_);
  EXPECT_EQ(nullptr, tgt->str_);

  tgt->i_ = 7.0F;
  tgt->j_ = 77.0F;
  EXPECT_EQ(77.0F, *src.x_);
  EXPECT_EQ(7.0F, src.y_);

  tgt->k_ = 99;
  EXPECT_EQ(99, src.y_);

  auto no = utl::init_from<a>(b{});
  EXPECT_FALSE(no.has_value());

  src.str_ = std::make_unique<test>();
  auto tgt1 = utl::init_from<a>(src);
  EXPECT_EQ(tgt1->str_, src.str_.get());
};

// The source holds a value that can neither be copied nor moved (mutex).
// Expected: the target gets a pointer or a const reference to this value, never
// to a copy of it. The pointer is always set, there is nothing to be missing.
TEST(init_from, pointer_to_value) {
  struct pool {
    std::mutex mutex_;
    int size_{0};
  };

  struct source {
    auto cista_members() { return std::tie(x_, pool_); }
    double x_{0.0};
    pool pool_;
  };

  struct target {
    pool const* const_ptr_;
    pool* ptr_;
    pool const& ref_;
  };

  auto src = source{};
  auto const tgt = utl::init_from<target>(src);
  ASSERT_TRUE(tgt.has_value());
  EXPECT_EQ(&src.pool_, tgt->const_ptr_);
  EXPECT_EQ(&src.pool_, tgt->ptr_);
  EXPECT_EQ(&src.pool_, &tgt->ref_);

  src.pool_.size_ = 3;
  EXPECT_EQ(3, tgt->const_ptr_->size_);
}
#endif
