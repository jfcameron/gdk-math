// © Joseph Cameron - MIT License

#include <string>

#include <jfc/catch.hpp>

#include "string_makers.h"
#include <jfc/types.h>

#include <gdk/math.h>

#include <array>
#include <cmath>
#include <stdexcept>

using namespace gdk::math;

namespace {
    template<typename T>
    vector3<T> turn_by(const quaternion<T> &aQ, const vector3<T> &aV) {
        using vec_type = vector3<T>;
        const vec_type axis{aQ.x, aQ.y, aQ.z};
        const vec_type t{
            2 * (axis.y * aV.z - axis.z * aV.y),
            2 * (axis.z * aV.x - axis.x * aV.z),
            2 * (axis.x * aV.y - axis.y * aV.x)};

        return vec_type{
            aV.x + aQ.w * t.x + (axis.y * t.z - axis.z * t.y),
            aV.y + aQ.w * t.y + (axis.z * t.x - axis.x * t.z),
            aV.z + aQ.w * t.z + (axis.x * t.y - axis.y * t.x)};
    }

    template<typename T>
    vector3<T> as_a_shader_would(const matrix4x4<T> &aM, const vector3<T> &aV) {
        using vec_type = vector3<T>;
        const auto e = [&aM](const std::size_t aColumn, const std::size_t aRow) {
            return aM.get(aColumn, aRow);
        };

        return vec_type{
            e(0, 0) * aV.x + e(1, 0) * aV.y + e(2, 0) * aV.z + e(3, 0),
            e(0, 1) * aV.x + e(1, 1) * aV.y + e(2, 1) * aV.z + e(3, 1),
            e(0, 2) * aV.x + e(1, 2) * aV.y + e(2, 2) * aV.z + e(3, 2)};
    }

    template<typename T>
    T rotation_difference(const quaternion<T> &a, const quaternion<T> &b) {
        const auto plus = std::sqrt((a.w - b.w) * (a.w - b.w) + (a.x - b.x) * (a.x - b.x)
            + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
        const auto minus = std::sqrt((a.w + b.w) * (a.w + b.w) + (a.x + b.x) * (a.x + b.x)
            + (a.y + b.y) * (a.y + b.y) + (a.z + b.z) * (a.z + b.z));

        return std::min(plus, minus);
    }

    template<typename T>
    const std::array<vector3<T>, 5> EULERS = {vector3<T>
        {0.3f, 0.6f, 0.4f}, {0.05f, 0, 0}, {1.1f, 0.7f, 0.3f}, {0.9f, 1.3f, 2.1f}, {-0.4f, 2.2f, -1.1f}};

    template<typename T>
    const std::array<vector3<T>, 4> POINTS = {vector3<T>
        {0.9f, 0.3f, 0.5f}, {-0.2f, 1.7f, 0.4f}, {1, 0, 0}, {0, 0, 1}};
}

TEMPLATE_LIST_TEST_CASE("mat4x4 constructors", "[mat4x4]", type::floating_point)
{
    using component_type = TestType;
    using mat_type = matrix4x4<component_type>;

    SECTION("Default constructor produces an identity matrix")
    {
        mat_type mat;

        REQUIRE(mat == mat_type::identity);
    }
}

TEMPLATE_LIST_TEST_CASE("mat4x4 operators", "[mat4x4]", type::floating_point)
{
    using component_type = TestType;
    using mat_type = matrix4x4<component_type>;

    SECTION("equality operator")
    {
        mat_type a, b;

        REQUIRE(a == b);
    }
}

TEMPLATE_LIST_TEST_CASE("mat4x4 rotation", "[mat4x4]", type::floating_point)
{
    using component_type = TestType;
    using mat_type = matrix4x4<component_type>;
    using quat_type = quaternion<component_type>;
    using vec_type = vector3<component_type>;

    SECTION("set_rotation encodes the rotation a shader will apply")
    {
        for (const auto &euler : EULERS<component_type>) {
            quat_type q;
            q.set_from_euler(euler);

            mat_type m;
            m.set_rotation(q);

            for (const auto &p : POINTS<component_type>) {
                const auto expected = turn_by(q, p);
                const auto actual = as_a_shader_would(m, p);

                REQUIRE(actual.x == Approx(expected.x).margin(1e-5));
                REQUIRE(actual.y == Approx(expected.y).margin(1e-5));
                REQUIRE(actual.z == Approx(expected.z).margin(1e-5));
            }
        }
    }

    SECTION("rotation() is the inverse of set_rotation()")
    {
        for (const auto &euler : EULERS<component_type>) {
            quat_type q;
            q.set_from_euler(euler);

            mat_type m;
            m.set_rotation(q);

            REQUIRE(rotation_difference(m.rotation(), q) < 1e-5);
        }
    }

    SECTION("**decomposition refuses a mirrored transform rather than silently unmirroring it**")
    {
        mat_type mirrored;
        mirrored.set_rotation_and_scale(quat_type::identity, {-1, 1, 1});

        REQUIRE(mirrored.determinant() < 0);

        REQUIRE(mirrored.scale().x == Approx(1.0));

        REQUIRE_THROWS_AS(mirrored.rotation(), std::domain_error);
        REQUIRE_THROWS_AS(mirrored.set_scale({2, 2, 2}), std::domain_error);
        REQUIRE_THROWS_AS(mirrored.set_rotation(quat_type::identity), std::domain_error);

        mat_type ordinary;
        ordinary.set_rotation_and_scale(quat_type::identity, {2, 3, 4});

        REQUIRE(ordinary.determinant() > 0);
        REQUIRE_NOTHROW(ordinary.rotation());
        REQUIRE_NOTHROW(ordinary.set_rotation(quat_type::identity));

        mat_type twice;
        twice.set_rotation_and_scale(quat_type::identity, {-1, -1, 1});

        REQUIRE(twice.determinant() > 0);
        REQUIRE_NOTHROW(twice.rotation());
    }

    SECTION("set_scale preserves the rotation")
    {
        for (const auto &euler : EULERS<component_type>) {
            quat_type q;
            q.set_from_euler(euler);

            mat_type m;
            m.set_rotation(q);
            m.set_scale({2.0f, 3.0f, 4.0f});

            const auto scale = m.scale();
            REQUIRE(scale.x == Approx(2.0f).margin(1e-4));
            REQUIRE(scale.y == Approx(3.0f).margin(1e-4));
            REQUIRE(scale.z == Approx(4.0f).margin(1e-4));

            REQUIRE(rotation_difference(m.rotation(), q) < 1e-4);
        }
    }

    SECTION("the vector multiply operators agree with the matrix")
    {
        for (const auto &euler : EULERS<component_type>) {
            quat_type q;
            q.set_from_euler(euler);

            mat_type m;
            m.set_rotation(q);

            for (const auto &p : POINTS<component_type>) {
                const auto expected = turn_by(q, p);

                const auto viaVector3 = m * p;
                const auto viaVector4 = m * vector4<component_type>(p.x, p.y, p.z, 1);
                const auto viaQuaternion = q * p;

                REQUIRE(viaVector3.x == Approx(expected.x).margin(1e-5));
                REQUIRE(viaVector3.y == Approx(expected.y).margin(1e-5));
                REQUIRE(viaVector3.z == Approx(expected.z).margin(1e-5));

                REQUIRE(viaVector4.x == Approx(expected.x).margin(1e-5));
                REQUIRE(viaVector4.y == Approx(expected.y).margin(1e-5));
                REQUIRE(viaVector4.z == Approx(expected.z).margin(1e-5));

                REQUIRE(viaQuaternion.x == Approx(expected.x).margin(1e-5));
                REQUIRE(viaQuaternion.y == Approx(expected.y).margin(1e-5));
                REQUIRE(viaQuaternion.z == Approx(expected.z).margin(1e-5));
            }
        }
    }

    SECTION("translation survives a rotation and comes back out of column 3")
    {
        quat_type q;
        q.set_from_euler({0.3f, 0.6f, 0.4f});

        mat_type m;
        m.set_translation({-7, 2, 3});
        m.set_rotation(q);

        const auto t = m.translation();
        REQUIRE(t.x == Approx(-7.0f).margin(1e-5));
        REQUIRE(t.y == Approx(2.0f).margin(1e-5));
        REQUIRE(t.z == Approx(3.0f).margin(1e-5));

        const vec_type p{0.9f, 0.3f, 0.5f};
        const auto expected = turn_by(q, p) + t;
        const auto actual = as_a_shader_would(m, p);

        REQUIRE(actual.x == Approx(expected.x).margin(1e-5));
        REQUIRE(actual.y == Approx(expected.y).margin(1e-5));
        REQUIRE(actual.z == Approx(expected.z).margin(1e-5));
    }
}

TEMPLATE_LIST_TEST_CASE("mat4x4 transpose", "[mat4x4]", type::floating_point)
{
    using component_type = TestType;
    using mat_type = matrix4x4<component_type>;
    using quat_type = quaternion<component_type>;

    SECTION("swapping twice returns the original")
    {
        mat_type m;
        m.set_translation({1, 2, 3});
        m.set_rotation(quat_type::identity);

        const mat_type original = m;

        m.transpose();
        m.transpose();

        REQUIRE(m == original);
    }

    SECTION("it exchanges the element at (a,b) with the one at (b,a)")
    {
        mat_type m;
        for (std::size_t column = 0; column < mat_type::order; ++column)
            for (std::size_t row = 0; row < mat_type::order; ++row)
                m.set(column, row, static_cast<component_type>(column * 4 + row));

        const mat_type original = m;
        m.transpose();

        for (std::size_t a = 0; a < mat_type::order; ++a)
            for (std::size_t b = 0; b < mat_type::order; ++b)
                REQUIRE(m.get(a, b) == Approx(original.get(b, a)));
    }

    SECTION("identity is its own transpose")
    {
        mat_type m = mat_type::identity;
        m.transpose();

        REQUIRE(m == mat_type::identity);
    }

    SECTION("transposed() returns a copy and leaves the receiver alone")
    {
        mat_type m;
        m.set_translation({5, 6, 7});

        const mat_type original = m;
        const auto transposed = m.transposed();

        REQUIRE(m == original);
        REQUIRE(transposed.get(0, 3) == Approx(original.get(3, 0)));
    }
}

TEMPLATE_LIST_TEST_CASE("mat4x4 inverse", "[mat4x4]", type::floating_point)
{
    using component_type = TestType;
    using mat_type = matrix4x4<component_type>;
    using quat_type = quaternion<component_type>;

    SECTION("a transform composed with its inverse is identity")
    {
        quat_type q;
        q.set_from_euler({0.3f, 0.6f, 0.4f});

        mat_type m;
        m.set_translation({2, -3, 4});
        m.set_rotation(q);

        mat_type inverted = m;
        inverted.inverse();

        const auto product = m * inverted;

        for (std::size_t a = 0; a < mat_type::order; ++a)
            for (std::size_t b = 0; b < mat_type::order; ++b)
                REQUIRE(product.get(a, b) == Approx(mat_type::identity.get(a, b)).margin(1e-4));
    }

    SECTION("inverting a singular matrix throws rather than producing NaN")
    {
        mat_type singular;
        singular.set_rotation_and_scale(quat_type::identity, {1, 0, 1});

        REQUIRE_THROWS_AS(singular.inverse(), std::domain_error);
    }
}

TEST_CASE("gdk::math::matrix4x4 constructors", "[mat4x4]")
{
    using mat = matrix4x4<float>;
    using quat = quaternion<float>;
    using vec = vector3<float>;

    SECTION("the sixteen component constructor fills the matrix in storage order")
    {
        const mat a(
             0,  1,  2,  3,
             4,  5,  6,  7,
             8,  9, 10, 11,
            12, 13, 14, 15);

        for (std::size_t k = 0; k < mat::order * mat::order; ++k)
            REQUIRE(a.get(k / mat::order, k % mat::order) == Approx(static_cast<float>(k)));

        REQUIRE((&a.front())[5] == Approx(5.0f));
    }

    SECTION("the transform constructor composes translation, rotation and scale")
    {
        const auto turn = quat::from_euler({0.3f, 0.6f, 0.4f});
        const mat a(vec(1, 2, 3), turn, vec(2, 2, 2));

        REQUIRE(a.translation() == vec(1, 2, 3));

        const auto scale = a.scale();
        REQUIRE(scale.x == Approx(2.0f));
        REQUIRE(scale.y == Approx(2.0f));
        REQUIRE(scale.z == Approx(2.0f));

        const auto recovered = a.rotation();
        REQUIRE(recovered.x == Approx(turn.x).margin(1e-5));
        REQUIRE(recovered.y == Approx(turn.y).margin(1e-5));
        REQUIRE(recovered.z == Approx(turn.z).margin(1e-5));
        REQUIRE(recovered.w == Approx(turn.w).margin(1e-5));
    }

    SECTION("the scale argument defaults to one")
    {
        const mat a(vec(4, 5, 6), quat::identity);

        REQUIRE(a.translation() == vec(4, 5, 6));
        REQUIRE(a.scale().x == Approx(1.0f));
    }
}

TEMPLATE_LIST_TEST_CASE("matrix4x4 inverse_affine", "[matrix4x4]", type::floating_point)
{
    using component_type = TestType;
    using quat_type = quaternion<component_type>;
    using vec_type = vector3<component_type>;
    using mat_type = matrix4x4<component_type>;

    SECTION("**it agrees with inversed() for any translation, rotation and scale**")
    {
        const vec_type translations[] = {{0, 0, 0}, {5, -2, 3}};
        const vec_type scales[] = {{1, 1, 1}, {2, 3, 4}, {-1, 2, 0.5f}};

        for (const auto &euler : EULERS<component_type>)
            for (const auto &translation : translations)
                for (const auto &scale : scales) {
                    const mat_type m(translation, quat_type(euler), scale);

                    auto fast = m;
                    fast.inverse_affine();

                    const auto full = m.inversed();

                    for (std::size_t column = 0; column < mat_type::order; ++column)
                        for (std::size_t row = 0; row < mat_type::order; ++row)
                            REQUIRE(fast.get(column, row) == Approx(full.get(column, row)).margin(1e-4));
                }
    }

    SECTION("it takes a transformed point back to where it started")
    {
        const mat_type m(vec_type{5, -2, 3}, quat_type(EULERS<component_type>[2]), vec_type{2, 3, 4});

        auto inverse = m;
        inverse.inverse_affine();

        const vec_type point{1, -7, 0.5f};
        const auto back = inverse * (m * point);

        REQUIRE(back.x == Approx(point.x).margin(1e-4));
        REQUIRE(back.y == Approx(point.y).margin(1e-4));
        REQUIRE(back.z == Approx(point.z).margin(1e-4));
    }

    SECTION("a zero scale axis has no inverse")
    {
        mat_type flat(vec_type{1, 2, 3}, quat_type::identity, vec_type{1, 0, 1});

        REQUIRE_THROWS_AS(flat.inverse_affine(), std::domain_error);
    }
}

TEMPLATE_LIST_TEST_CASE("matrix4x4 decomposition with a zero scale axis", "[matrix4x4]", type::floating_point)
{
    using component_type = TestType;
    using quat_type = quaternion<component_type>;
    using vec_type = vector3<component_type>;
    using mat_type = matrix4x4<component_type>;

    const vec_type flattened[] = {{0, 1, 1}, {1, 0, 1}, {1, 1, 0}};

    SECTION("**rotation() rebuilds one zero axis from the other two rather than returning NaN**")
    {
        for (const auto &euler : EULERS<component_type>)
            for (const auto &scale : flattened) {
                const quat_type q(euler);
                const mat_type m(vec_type{1, 2, 3}, q, scale);

                REQUIRE(rotation_difference(m.rotation(), q) < 1e-4);
            }
    }

    SECTION("so set_scale brings a flattened transform back")
    {
        for (const auto &euler : EULERS<component_type>)
            for (const auto &scale : flattened) {
                const quat_type q(euler);
                mat_type m(vec_type{1, 2, 3}, q, scale);

                m.set_scale({2, 3, 4});

                const auto restored = m.scale();
                REQUIRE(restored.x == Approx(2.0).margin(1e-4));
                REQUIRE(restored.y == Approx(3.0).margin(1e-4));
                REQUIRE(restored.z == Approx(4.0).margin(1e-4));

                REQUIRE(rotation_difference(m.rotation(), q) < 1e-4);
                REQUIRE(m.translation() == vec_type{1, 2, 3});
            }
    }

    SECTION("two zero axes describe no single rotation, and say so")
    {
        mat_type m(vec_type{1, 2, 3}, quat_type(EULERS<component_type>[0]), vec_type{0, 0, 1});

        REQUIRE_THROWS_AS(m.rotation(), std::domain_error);
        REQUIRE_THROWS_AS(m.set_scale({1, 1, 1}), std::domain_error);
    }
}

TEMPLATE_LIST_TEST_CASE("matrix4x4 determinant and inverse of a general matrix", "[matrix4x4]", type::floating_point)
{
    using mat_type = matrix4x4<TestType>;

    mat_type m;
    m.set(2, 0, 1, 3,
          1, 3, 0, 2,
          0, 1, 4, 1,
          3, 2, 1, 5);

    SECTION("the determinant")
    {
        REQUIRE(m.determinant() == Approx(5.0).margin(1e-4));
    }

    SECTION("the inverse")
    {
        const std::array<double, 16> expected{
             8.6,  4.8, -0.4, -7.0,
             1.0,  1.0,  0.0, -1.0,
             1.2,  0.6,  0.2, -1.0,
            -5.8, -3.4,  0.2,  5.0};

        const auto inverse = m.inversed();

        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                REQUIRE(inverse.get(column, row) == Approx(expected[column * 4 + row]).margin(1e-3));
    }

    SECTION("a repeated column is singular")
    {
        mat_type repeated;
        repeated.set(1, 2, 3, 4,
                     1, 2, 3, 4,
                     0, 1, 0, 2,
                     5, 0, 1, 1);

        REQUIRE(repeated.determinant() == 0);
        REQUIRE_THROWS_AS(repeated.inverse(), std::domain_error);
    }
}

TEMPLATE_LIST_TEST_CASE("matrix4x4 rotation and the quaternion's sign and length", "[matrix4x4]", type::floating_point)
{
    using mat_type = matrix4x4<TestType>;
    using quat_type = quaternion<TestType>;

    const auto unit = [](const TestType aX, const TestType aY, const TestType aZ, const TestType aW) {
        const auto length = std::sqrt(aX * aX + aY * aY + aZ * aZ + aW * aW);

        return quat_type(aX / length, aY / length, aZ / length, aW / length);
    };

    const auto require_rotation = [](const quat_type &aGiven, const quat_type &aExpected) {
        mat_type m;
        m.set_rotation_and_scale(aGiven, vector3<TestType>(1, 1, 1));

        const auto actual = m.rotation();

        REQUIRE(actual.x == Approx(aExpected.x).margin(1e-4));
        REQUIRE(actual.y == Approx(aExpected.y).margin(1e-4));
        REQUIRE(actual.z == Approx(aExpected.z).margin(1e-4));
        REQUIRE(actual.w == Approx(aExpected.w).margin(1e-4));
    };

    const auto negated = [](const quat_type &aQ) {
        return quat_type(-aQ.x, -aQ.y, -aQ.z, -aQ.w);
    };

    SECTION("w is kept positive while the diagonal sums above zero")
    {
        const auto q = unit(0.1f, -0.2f, 0.3f, 0.9f);

        require_rotation(q, q);
        require_rotation(negated(q), q);
    }

    SECTION("w is kept positive even where x is the larger")
    {
        const auto q = unit(-0.82f, 0, 0, 0.57f);

        require_rotation(q, q);
        require_rotation(negated(q), q);
    }

    SECTION("below that, the largest of x, y and z is kept positive")
    {
        for (const auto &q : {unit(0.9f, 0.1f, -0.2f, -0.3f), unit(0.1f, 0.9f, -0.2f, -0.3f),
            unit(0.1f, -0.2f, 0.9f, -0.3f)}) {
            require_rotation(q, q);
            require_rotation(negated(q), q);
        }
    }

    SECTION("x and y tied goes to y")
    {
        const auto q = unit(1, 1, 0, 0);

        require_rotation(q, q);
        require_rotation(negated(q), q);
    }

    SECTION("a quaternion's length does not change the rotation")
    {
        const auto q = unit(0.3f, -0.5f, 0.2f, 0.7f);
        const vector3<TestType> scale(2, 3, 4);

        mat_type expected;
        expected.set_rotation_and_scale(q, scale);

        mat_type actual;
        actual.set_rotation_and_scale(q * TestType(3), scale);

        for (std::size_t column = 0; column < 3; ++column)
            for (std::size_t row = 0; row < 3; ++row)
                REQUIRE(actual.get(column, row) == Approx(expected.get(column, row)).margin(1e-4));
    }

    SECTION("the identity is exact, and leaves the last row and column alone")
    {
        mat_type m;
        m.set_translation({1, 2, 3});
        m.set_rotation_and_scale(quat_type::identity, {2, 3, 4});

        REQUIRE(m.get(0, 0) == 2);
        REQUIRE(m.get(1, 1) == 3);
        REQUIRE(m.get(2, 2) == 4);
        REQUIRE(m.get(1, 0) == 0);
        REQUIRE(m.get(0, 3) == 0);
        REQUIRE(m.get(3, 3) == 1);
        REQUIRE(m.translation().z == 3);
    }
}
