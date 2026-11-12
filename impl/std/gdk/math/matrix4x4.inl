// © Joseph Cameron - MIT License

#ifndef GDK_MATH_IMPL_STD_MATRIX4X4_INL
#define GDK_MATH_IMPL_STD_MATRIX4X4_INL

namespace gdk::math {
    template<floating_point_component component_type>
    constexpr std::size_t matrix4x4<component_type>::index(order_type aX, order_type aY) const {
        return aX * order + aY;
    }

    template<floating_point_component component_type>
    constexpr component_type matrix4x4<component_type>::basis_determinant() const {
        return get(0, 0) * (get(1, 1) * get(2, 2) - get(2, 1) * get(1, 2))
             - get(1, 0) * (get(0, 1) * get(2, 2) - get(2, 1) * get(0, 2))
             + get(2, 0) * (get(0, 1) * get(1, 2) - get(1, 1) * get(0, 2));
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::set(const order_type aX, const order_type aY,
        const component_type aValue) {
        m[index(aX, aY)] = aValue;
    }

    template<floating_point_component component_type>
    constexpr component_type &matrix4x4<component_type>::get(const order_type aX, const order_type aY) {
        return m[index(aX, aY)];
    }

    template<floating_point_component component_type>
    constexpr const component_type &matrix4x4<component_type>::get(const order_type aX,
        const order_type aY) const {
        return m[index(aX, aY)];
    }

    template<floating_point_component component_type>
    constexpr const component_type &matrix4x4<component_type>::front() const {
        return m.front();
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::set_to_identity() {
        *this = matrix4x4<component_type>();
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::set_translation(const vector3_type &aTranslation) {
        set(3, 0, aTranslation.x);
        set(3, 1, aTranslation.y);
        set(3, 2, aTranslation.z);
    }

    template<floating_point_component component_type>
    constexpr typename matrix4x4<component_type>::vector3_type
    matrix4x4<component_type>::translation() const {
        return vector3_type(get(3, 0), get(3, 1), get(3, 2));
    }

    template<floating_point_component component_type>
    typename matrix4x4<component_type>::quaternion_type
    matrix4x4<component_type>::rotation() const {
        if (basis_determinant() < 0) throw std::domain_error(
            "matrix4x4::rotation() on a mirrored transform: no rotation describes a negative "
            "determinant, and scale() cannot carry the sign to put it back");

        const vector3_type scale = this->scale();

        std::array<vector3_type, 3> axes{};
        std::size_t zeroAxes = 0;

        for (order_type column = 0; column < 3; ++column) {
            const auto length = scale[column];

            if (length == 0) {
                ++zeroAxes;

                continue;
            }

            axes[column] = {get(column, 0) / length, get(column, 1) / length, get(column, 2) / length};
        }

        if (zeroAxes > 1) throw std::domain_error(
            "matrix4x4::rotation() with two or more zero scale axes: no single rotation describes it");

        for (order_type column = 0; column < 3; ++column)
            if (scale[column] == 0)
                axes[column] = axes[(column + 1) % 3].cross_product(axes[(column + 2) % 3]);

        const auto r = [&axes](const order_type aRow, const order_type aColumn) {
            return axes[aColumn][aRow];
        };

        const component_type one = 1;
        const component_type trace = r(0, 0) + r(1, 1) + r(2, 2);

        const std::array<std::array<component_type, 4>, 4> products{{
            {one + r(0, 0) - r(1, 1) - r(2, 2), r(0, 1) + r(1, 0), r(0, 2) + r(2, 0), r(2, 1) - r(1, 2)},
            {r(0, 1) + r(1, 0), one - r(0, 0) + r(1, 1) - r(2, 2), r(1, 2) + r(2, 1), r(0, 2) - r(2, 0)},
            {r(0, 2) + r(2, 0), r(1, 2) + r(2, 1), one - r(0, 0) - r(1, 1) + r(2, 2), r(1, 0) - r(0, 1)},
            {r(2, 1) - r(1, 2), r(0, 2) - r(2, 0), r(1, 0) - r(0, 1), one + trace}}};

        const std::size_t largest = trace > 0 ? 3
            : r(0, 0) > r(1, 1) && r(0, 0) > r(2, 2) ? 0
            : r(1, 1) > r(2, 2) ? 1 : 2;

        const auto &column = products[largest];
        const component_type divisor = 2 * std::sqrt(column[largest]);

        return quaternion_type(column[0] / divisor, column[1] / divisor, column[2] / divisor, column[3] / divisor);
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::set_rotation_and_scale(const quaternion_type &aRotation,
        const vector3_type &aScale) {
        const vector3_type axis(aRotation.x, aRotation.y, aRotation.z);
        const vector3_type doubled = axis * (2 / aRotation.dot_product(aRotation));
        const vector3_type spin = doubled * aRotation.w;

        const component_type one = 1;

        set(0, 0, aScale.x * (one - axis.y * doubled.y - axis.z * doubled.z));
        set(0, 1, aScale.x * (axis.x * doubled.y + spin.z));
        set(0, 2, aScale.x * (axis.x * doubled.z - spin.y));

        set(1, 0, aScale.y * (axis.y * doubled.x - spin.z));
        set(1, 1, aScale.y * (one - axis.x * doubled.x - axis.z * doubled.z));
        set(1, 2, aScale.y * (axis.y * doubled.z + spin.x));

        set(2, 0, aScale.z * (axis.z * doubled.x + spin.y));
        set(2, 1, aScale.z * (axis.z * doubled.y - spin.x));
        set(2, 2, aScale.z * (one - axis.x * doubled.x - axis.y * doubled.y));
    }

    template<floating_point_component component_type>
    void matrix4x4<component_type>::set_rotation(const quaternion_type &aRotation) {
        if (basis_determinant() < 0) throw std::domain_error(
            "matrix4x4::set_rotation() on a mirrored transform: scale() cannot carry the sign, so "
            "the mirror would be silently lost");

        return set_rotation_and_scale(aRotation, scale());
    }

    template<floating_point_component component_type>
    void matrix4x4<component_type>::set_scale(const vector3_type &aScale) {
        return set_rotation_and_scale(rotation(), aScale);
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::transpose() {
        for (order_type i{0}; i < order; ++i)
            for (order_type j{static_cast<order_type>(i + 1)}; j < order; ++j)
                {
                    const auto held = get(i, j);
                    get(i, j) = get(j, i);
                    get(j, i) = held;
                }
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type> matrix4x4<component_type>::transposed() const {
        matrix4x4<component_type> a = *this;

        a.transpose();

        return a;
    }

    template<floating_point_component component_type>
    constexpr component_type matrix4x4<component_type>::cofactor(const order_type aColumn,
        const order_type aRow) const {
        const auto kept = [this, aColumn, aRow](const order_type aKeptColumn, const order_type aKeptRow) {
            return get(aKeptColumn < aColumn ? aKeptColumn : aKeptColumn + 1,
                aKeptRow < aRow ? aKeptRow : aKeptRow + 1);
        };

        const component_type remainder = kept(0, 0) * (kept(1, 1) * kept(2, 2) - kept(2, 1) * kept(1, 2))
            - kept(1, 0) * (kept(0, 1) * kept(2, 2) - kept(2, 1) * kept(0, 2))
            + kept(2, 0) * (kept(0, 1) * kept(1, 2) - kept(1, 1) * kept(0, 2));

        return (aColumn + aRow) % 2 ? -remainder : remainder;
    }

    template<floating_point_component component_type>
    constexpr component_type matrix4x4<component_type>::determinant() const {
        return get(0, 0) * cofactor(0, 0) + get(0, 1) * cofactor(0, 1)
            + get(0, 2) * cofactor(0, 2) + get(0, 3) * cofactor(0, 3);
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type> matrix4x4<component_type>::inversed() const {
        matrix4x4<component_type> a = *this;

        a.inverse();

        return a;
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::inverse() {
        const std::array<component_type, order * order> adjugate{
            cofactor(0, 0), cofactor(1, 0), cofactor(2, 0), cofactor(3, 0),
            cofactor(0, 1), cofactor(1, 1), cofactor(2, 1), cofactor(3, 1),
            cofactor(0, 2), cofactor(1, 2), cofactor(2, 2), cofactor(3, 2),
            cofactor(0, 3), cofactor(1, 3), cofactor(2, 3), cofactor(3, 3)};

        const component_type expansion = get(0, 0) * adjugate[0] + get(0, 1) * adjugate[4]
            + get(0, 2) * adjugate[8] + get(0, 3) * adjugate[12];

        if (expansion == 0) throw std::domain_error("cannot invert a singular matrix4x4");

        const component_type reciprocal = component_type(1) / expansion;

        for (order_type i = 0; i < order * order; ++i) m[i] = adjugate[i] * reciprocal;
    }

    template<floating_point_component component_type>
    constexpr void matrix4x4<component_type>::inverse_affine() {
        component_type inverseLengthsSquared[3] = {};

        for (order_type column = 0; column < 3; ++column) {
            const auto lengthSquared = get(column, 0) * get(column, 0) + get(column, 1) * get(column, 1)
                + get(column, 2) * get(column, 2);

            if (lengthSquared == 0) throw std::domain_error(
                "matrix4x4::inverse_affine() on a transform with a zero scale axis: it has no inverse");

            inverseLengthsSquared[column] = component_type(1) / lengthSquared;
        }

        const vector3_type t = translation();

        matrix4x4<component_type> result;

        for (order_type row = 0; row < 3; ++row) {
            for (order_type column = 0; column < 3; ++column)
                result.set(column, row, get(row, column) * inverseLengthsSquared[row]);

            result.set(3, row, -(get(row, 0) * t.x + get(row, 1) * t.y + get(row, 2) * t.z)
                * inverseLengthsSquared[row]);
        }

        *this = result;
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type> &matrix4x4<component_type>::set(
        const component_type m00, const component_type m01, const component_type m02, const component_type m03, 
        const component_type m10, const component_type m11, const component_type m12, const component_type m13,
        const component_type m20, const component_type m21, const component_type m22, const component_type m23, 
        const component_type m30, const component_type m31, const component_type m32, const component_type m33) {
        set(0, 0, m00); 
        set(0, 1, m01); 
        set(0, 2, m02); 
        set(0, 3, m03);

        set(1, 0, m10); 
        set(1, 1, m11); 
        set(1, 2, m12); 
        set(1, 3, m13);

        set(2, 0, m20); 
        set(2, 1, m21); 
        set(2, 2, m22); 
        set(2, 3, m23);

        set(3, 0, m30); 
        set(3, 1, m31); 
        set(3, 2, m32);
        set(3, 3, m33);

        return *this;
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type> &matrix4x4<component_type>::multiply(const matrix4x4 &right) {
        set(
            get(0, 0) * right.get(0, 0) + get(1, 0) * right.get(0, 1) + get(2, 0) * right.get(0, 2) + get(3, 0) * right.get(0, 3),
            get(0, 1) * right.get(0, 0) + get(1, 1) * right.get(0, 1) + get(2, 1) * right.get(0, 2) + get(3, 1) * right.get(0, 3),
            get(0, 2) * right.get(0, 0) + get(1, 2) * right.get(0, 1) + get(2, 2) * right.get(0, 2) + get(3, 2) * right.get(0, 3),
            get(0, 3) * right.get(0, 0) + get(1, 3) * right.get(0, 1) + get(2, 3) * right.get(0, 2) + get(3, 3) * right.get(0, 3),
            get(0, 0) * right.get(1, 0) + get(1, 0) * right.get(1, 1) + get(2, 0) * right.get(1, 2) + get(3, 0) * right.get(1, 3),
            get(0, 1) * right.get(1, 0) + get(1, 1) * right.get(1, 1) + get(2, 1) * right.get(1, 2) + get(3, 1) * right.get(1, 3),
            get(0, 2) * right.get(1, 0) + get(1, 2) * right.get(1, 1) + get(2, 2) * right.get(1, 2) + get(3, 2) * right.get(1, 3),
            get(0, 3) * right.get(1, 0) + get(1, 3) * right.get(1, 1) + get(2, 3) * right.get(1, 2) + get(3, 3) * right.get(1, 3),
            get(0, 0) * right.get(2, 0) + get(1, 0) * right.get(2, 1) + get(2, 0) * right.get(2, 2) + get(3, 0) * right.get(2, 3),
            get(0, 1) * right.get(2, 0) + get(1, 1) * right.get(2, 1) + get(2, 1) * right.get(2, 2) + get(3, 1) * right.get(2, 3),
            get(0, 2) * right.get(2, 0) + get(1, 2) * right.get(2, 1) + get(2, 2) * right.get(2, 2) + get(3, 2) * right.get(2, 3),
            get(0, 3) * right.get(2, 0) + get(1, 3) * right.get(2, 1) + get(2, 3) * right.get(2, 2) + get(3, 3) * right.get(2, 3),
            get(0, 0) * right.get(3, 0) + get(1, 0) * right.get(3, 1) + get(2, 0) * right.get(3, 2) + get(3, 0) * right.get(3, 3),
            get(0, 1) * right.get(3, 0) + get(1, 1) * right.get(3, 1) + get(2, 1) * right.get(3, 2) + get(3, 1) * right.get(3, 3),
            get(0, 2) * right.get(3, 0) + get(1, 2) * right.get(3, 1) + get(2, 2) * right.get(3, 2) + get(3, 2) * right.get(3, 3),
            get(0, 3) * right.get(3, 0) + get(1, 3) * right.get(3, 1) + get(2, 3) * right.get(3, 2) + get(3, 3) * right.get(3, 3));

        return *this;
    }

    template<floating_point_component component_type>
    typename matrix4x4<component_type>::vector3_type matrix4x4<component_type>::scale() const {
        return {
            std::sqrt(get(0, 0) * get(0, 0) + get(0, 1) * get(0, 1) + get(0, 2) * get(0, 2)),
            std::sqrt(get(1, 0) * get(1, 0) + get(1, 1) * get(1, 1) + get(1, 2) * get(1, 2)),
            std::sqrt(get(2, 0) * get(2, 0) + get(2, 1) * get(2, 1) + get(2, 2) * get(2, 2))
        };
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type> matrix4x4<component_type>::operator*(const matrix4x4 &other) const {
        matrix4x4 copy(*this);
        copy *= other;

        return copy;
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type> &matrix4x4<component_type>::operator*=(const matrix4x4 &other) {
        multiply(other);

        return *this;
    }

    template<floating_point_component component_type>
    constexpr bool matrix4x4<component_type>::operator==(const matrix4x4<component_type> &other) const {
        for(order_type i = 0; i < order; ++i) for (order_type j{0}; j < order; ++j)
            if (get(i, j) != other.get(i, j))
                return false;

        return true;
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type>::matrix4x4(
        const component_type a00, const component_type a01, const component_type a02, const component_type a03, 
        const component_type a10, const component_type a11, const component_type a12, const component_type a13,
        const component_type a20, const component_type a21, const component_type a22, const component_type a23, 
        const component_type a30, const component_type a31, const component_type a32, const component_type a33) {
        set(
            a00, a01, a02, a03, 
            a10, a11, a12, a13, 
            a20, a21, a22, a23, 
            a30, a31, a32, a33);
    }

    template<floating_point_component component_type>
    constexpr matrix4x4<component_type>::matrix4x4(
        const vector3_type &aTranslationComponent, 
        const quaternion_type &aRotationComponent,
        const vector3_type &aScale) {
        set_to_identity();
        set_rotation_and_scale(aRotationComponent, aScale);
        set_translation(aTranslationComponent);
    }

    template<floating_point_component component_type> 
    const matrix4x4<component_type> matrix4x4<component_type>::identity = matrix4x4<component_type>();
}

#endif
