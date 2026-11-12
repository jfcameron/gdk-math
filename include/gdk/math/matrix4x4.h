// © Joseph Cameron - MIT License

#ifndef GDK_MATH_MATRIX4X4_H
#define GDK_MATH_MATRIX4X4_H

#include <gdk/math/concepts.h>
#include <gdk/math/storage.inl> // varies by implementation 

#include <gdk/math/quaternion.h>
#include <gdk/math/vector2.h>
#include <gdk/math/vector3.h>
#include <gdk/math/vector4.h>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <cmath>
#include <iosfwd>
#include <type_traits>

namespace gdk::math {
    /// \brief 4 by 4 matrix used to calculate 3D transformations.
    /// - **right-handed**: +X right, +Y up, +Z back
    /// - **column-major**: data layout is column first 
    /// - **Storage order is part of the interface, it does not vary with implementations.** 
    template<floating_point_component component_type_param = float>
    class matrix4x4 final : public matrix4x4_storage<component_type_param> {
    public:

        using component_type = component_type_param;
        using order_type = std::size_t;
        using quaternion_type = quaternion<component_type_param>;
        using vector2_type = vector2<component_type_param>;
        using vector3_type = vector3<component_type_param>;

        using matrix4x4_storage<component_type_param>::order;

        static const matrix4x4<component_type> identity; 

    private: 
        using matrix4x4_storage<component_type_param>::m;

        constexpr std::size_t index(order_type aX, order_type aY) const;

        //! determinant of the upper-left 3x3. Negative means the basis is mirrored.
        [[nodiscard]] constexpr component_type basis_determinant() const;

        //! the signed determinant of what is left without one column and one row
        [[nodiscard]] constexpr component_type cofactor(const order_type aColumn, const order_type aRow) const;

    public:
        //! write one element. **Column first, row second.** Unchecked: each must be less than order.
        constexpr void set(const order_type aX, const order_type aY, const component_type aValue);

        //! one element, column first, row second. Unchecked: each must be less than order.
        constexpr component_type &get(const order_type aX, const order_type aY);
        [[nodiscard]] constexpr const component_type &get(const order_type aX, const order_type aY) const;

        //! first of the sixteen contiguous components, column-major
        [[nodiscard]] constexpr const component_type &front() const;

        //! Sets the matrix to an identity matrix
        constexpr void set_to_identity();

        //! set the translation components directly
        constexpr void set_translation(const vector3_type &aTranslation);

        //! get the translation vector from this matrix
        [[nodiscard]] constexpr vector3_type translation() const;

        //! get the rotation as a quaternion. Throws std::domain_error for a mirrored transform, or two zero scale axes.
        [[nodiscard]] quaternion_type rotation() const;

        //! set the rotation component directly (rotation and scale use the same components of a 4x4 matrix)
        constexpr void set_rotation_and_scale(const quaternion_type &aRotation, const vector3_type &aScale);

        //! sets the rotation while preserving scaling
        void set_rotation(const quaternion_type &aRotation);

        //! sets the scale while preserving rotation. Throws std::domain_error where rotation() would.
        void set_scale(const vector3_type &aScale);

        //! transpose the matrix in place
        constexpr void transpose();

        //! get the transpose matrix, leaving this one alone
        [[nodiscard]] constexpr matrix4x4<component_type> transposed() const;

        //! the determinant. Zero means the matrix is singular and cannot be inverted.
        [[nodiscard]] constexpr component_type determinant() const;

        //! convert this matrix to its inverse
        constexpr void inverse();

        //! get the inverse, leaving this one alone
        [[nodiscard]] constexpr matrix4x4<component_type> inversed() const;

        //! the inverse of a translation, rotation and per-axis scale, faster than inverse(); no shear or projection.
        /// Throws std::domain_error for a zero scale axis.
        constexpr void inverse_affine();

        //! assign values to all 16 elements of the matrix
        constexpr matrix4x4<component_type> &set(
            const component_type m00, const component_type m01, const component_type m02, const component_type m03, 
            const component_type m10, const component_type m11, const component_type m12, const component_type m13,
            const component_type m20, const component_type m21, const component_type m22, const component_type m23, 
            const component_type m30, const component_type m31, const component_type m32, const component_type m33);

        //! multiply the matrix against another
        constexpr matrix4x4<component_type> &multiply(const matrix4x4 &right);

        //! gets the scaling factor from the internal rotation matrix
        [[nodiscard]] vector3_type scale() const;

        //! returns a new matrix which is the result of a multiplication
        [[nodiscard]] constexpr matrix4x4 operator*(const matrix4x4 &other) const;

        //! alias for multiply
        constexpr matrix4x4 &operator*=(const matrix4x4 &other);

        matrix4x4 &operator=(const matrix4x4&) = default; 

        //! component-wise equivalance
        [[nodiscard]] constexpr bool operator==(const matrix4x4<component_type> &other) const;

        constexpr matrix4x4(
            const component_type a00, const component_type a01, const component_type a02, const component_type a03, 
            const component_type a10, const component_type a11, const component_type a12, const component_type a13,
            const component_type a20, const component_type a21, const component_type a22, const component_type a23, 
            const component_type a30, const component_type a31, const component_type a32, const component_type a33);

        constexpr matrix4x4(
            const vector3_type &aTranslationComponent, 
            const quaternion_type &aRotationComponent,
            const vector3_type &aScale = vector3_type(1));

        matrix4x4() = default;
        matrix4x4(const matrix4x4<component_type>&) = default;
        matrix4x4(matrix4x4<component_type>&&) = default;
        ~matrix4x4() = default;
    };
}

#include <gdk/math/matrix4x4.inl> // varies by implementation 

#endif
