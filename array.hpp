#pragma once

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <new>
#include <utility>

template< typename T >
class Array final
{
public:
    class Iterator
    {
    public:
        Iterator()
            : m_array( nullptr )
            , m_index( 0 )
            , m_reverse( false )
        {}

        const T& get() const
        {
            assert( valid() );
            return m_array->m_data[ m_index ];
        }

        void set( const T& value )
        {
            assert( valid() );
            m_array->m_data[ m_index ] = value;
        }

        void next()
        {
            assert( hasNext() );
            if ( m_reverse )
                --m_index;
            else
                ++m_index;
        }

        bool hasNext() const
        {
            if ( m_array == nullptr )
                return false;
            return m_reverse ? m_index >= 0 : m_index < m_array->m_size;
        }

        T& operator*() const
        {
            assert( valid() );
            return m_array->m_data[ m_index ];
        }

        Iterator& operator++()
        {
            next();
            return *this;
        }

        Iterator operator++( int )
        {
            Iterator copy( *this );
            next();
            return copy;
        }

        bool operator==( const Iterator& other ) const
        {
            return m_array == other.m_array &&
                   m_index == other.m_index &&
                   m_reverse == other.m_reverse;
        }

        bool operator!=( const Iterator& other ) const
        {
            return !( *this == other );
        }

    private:
        Iterator( Array* array, int index, bool reverse )
            : m_array( array )
            , m_index( index )
            , m_reverse( reverse )
        {}

        bool valid() const
        {
            return m_array != nullptr &&
                   m_index >= 0 &&
                   m_index < m_array->m_size;
        }

    private:
        Array* m_array;
        int m_index;
        bool m_reverse;

        friend class Array;
    };

    class ConstIterator
    {
    public:
        ConstIterator()
            : m_iterator()
        {}

        ConstIterator( const Iterator& other )
            : m_iterator( other )
        {}

        const T& get() const
        {
            return m_iterator.get();
        }

        void next()
        {
            m_iterator.next();
        }

        bool hasNext() const
        {
            return m_iterator.hasNext();
        }

        const T& operator*() const
        {
            return *m_iterator;
        }

        ConstIterator& operator++()
        {
            ++m_iterator;
            return *this;
        }

        ConstIterator operator++( int )
        {
            ConstIterator copy( *this );
            m_iterator++;
            return copy;
        }

        bool operator==( const ConstIterator& other ) const
        {
            return m_iterator == other.m_iterator;
        }

        bool operator!=( const ConstIterator& other ) const
        {
            return !( *this == other );
        }

    private:
        ConstIterator( const Array* array, int index, bool reverse )
            : m_iterator( const_cast<Array*>( array ), index, reverse )
        {}

    private:
        Iterator m_iterator;

        friend class Array;
    };

public:
    Array()
        : m_data( allocate( DEFAULT_CAPACITY ) )
        , m_size( 0 )
        , m_capacity( DEFAULT_CAPACITY )
    {}

    explicit Array( int capacity )
        : m_data( nullptr )
        , m_size( 0 )
        , m_capacity( capacity < 0 ? 0 : capacity )
    {
        assert( capacity >= 0 );
        m_data = allocate( m_capacity );
    }

    Array( const Array& other )
        : m_data( nullptr )
        , m_size( 0 )
        , m_capacity( other.m_size )
    {
        m_data = allocate( m_capacity );
        try
        {
            for ( ; m_size < other.m_size; ++m_size )
            {
                void* ptr = static_cast<void*>( m_data + m_size );
                new ( ptr ) T( other.m_data[ m_size ] );
            }
        }
        catch ( ... )
        {
            destroyElements();
            deallocate( m_data );
            throw;
        }
    }

    Array( Array&& other ) noexcept
        : m_data( other.m_data )
        , m_size( other.m_size )
        , m_capacity( other.m_capacity )
    {
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
    }

    ~Array()
    {
        release();
    }

    Array& operator=( const Array& other )
    {
        if ( this != &other )
        {
            Array copy( other );
            swap( copy );
        }
        return *this;
    }

    Array& operator=( Array&& other ) noexcept
    {
        if ( this != &other )
        {
            release();
            m_data = other.m_data;
            m_size = other.m_size;
            m_capacity = other.m_capacity;
            other.m_data = nullptr;
            other.m_size = 0;
            other.m_capacity = 0;
        }
        return *this;
    }

    int insert( const T& value )
    {
        return insert( m_size, value );
    }

    int insert( int index, const T& value )
    {
        assert( index >= 0 && index <= m_size );
        if ( isElementOfThis( value ) )
        {
            T detached( value );
            return insertImpl( index, detached );
        }
        return insertImpl( index, value );
    }

    void remove( int index )
    {
        assert( index >= 0 && index < m_size );

        int dead = index;
        try
        {
            for ( int i = index; i < m_size - 1; ++i )
            {
                dead = i;
                m_data[ i ].~T();
                new ( m_data + i ) T( std::move_if_noexcept( m_data[ i + 1 ] ) );
            }
        }
        catch ( ... )
        {
            for ( int i = m_size - 1; i > dead; --i )
                m_data[ i ].~T();
            m_size = dead;
            throw;
        }

        m_data[ m_size - 1 ].~T();
        --m_size;
    }

    const T& operator[]( int index ) const
    {
        assert( index >= 0 && index < m_size );
        return m_data[ index ];
    }

    T& operator[]( int index )
    {
        assert( index >= 0 && index < m_size );
        return m_data[ index ];
    }

    int size() const
    {
        return m_size;
    }

    int capacity() const
    {
        return m_capacity;
    }

    Iterator iterator()
    {
        return Iterator( this, 0, false );
    }

    ConstIterator iterator() const
    {
        return ConstIterator( this, 0, false );
    }

    Iterator reverseIterator()
    {
        return Iterator( this, m_size - 1, true );
    }

    ConstIterator reverseIterator() const
    {
        return ConstIterator( this, m_size - 1, true );
    }

    Iterator begin()
    {
        return Iterator( this, 0, false );
    }

    Iterator end()
    {
        return Iterator( this, m_size, false );
    }

    ConstIterator begin() const
    {
        return ConstIterator( this, 0, false );
    }

    ConstIterator end() const
    {
        return ConstIterator( this, m_size, false );
    }

    ConstIterator cbegin() const
    {
        return ConstIterator( this, 0, false );
    }

    ConstIterator cend() const
    {
        return ConstIterator( this, m_size, false );
    }

    void swap( Array& other ) noexcept
    {
        std::swap( m_data, other.m_data );
        std::swap( m_size, other.m_size );
        std::swap( m_capacity, other.m_capacity );
    }

private:
    static T* allocate( int capacity )
    {
        if ( capacity <= 0 )
            return nullptr;

        void* memory = std::malloc( sizeof( T ) * static_cast<std::size_t>( capacity ) );
        if ( memory == nullptr )
            throw std::bad_alloc();
        return static_cast<T*>( memory );
    }

    static void deallocate( T* data ) noexcept
    {
        std::free( data );
    }

    void destroyElements() noexcept
    {
        for ( int i = 0; i < m_size; ++i )
            m_data[ i ].~T();
        m_size = 0;
    }

    void release() noexcept
    {
        destroyElements();
        deallocate( m_data );
        m_data = nullptr;
        m_capacity = 0;
    }

    int increaseCapacity() const
    {
        return m_capacity == 0 ? DEFAULT_CAPACITY : m_capacity * 2;
    }

    void reserve( int capacity )
    {
        if ( capacity <= m_capacity )
            return;

        T* data = allocate( capacity );
        int constructed = 0;
        try
        {
            for ( ; constructed < m_size; ++constructed )
            {
                void* ptr = static_cast<void*>( data + constructed );
                new ( ptr ) T( std::move_if_noexcept( m_data[ constructed ] ) );
            }
        }
        catch ( ... )
        {
            for ( int i = 0; i < constructed; ++i )
                data[ i ].~T();
            deallocate( data );
            throw;
        }

        for ( int i = 0; i < m_size; ++i )
            m_data[ i ].~T();
        deallocate( m_data );
        m_data = data;
        m_capacity = capacity;
    }

    bool isElementOfThis( const T& value ) const
    {
        if ( m_size == 0 )
            return false;

        const T* address = &value;
        return !std::less<const T*>()( address, m_data ) &&
               std::less<const T*>()( address, m_data + m_size );
    }

    int insertImpl( int index, const T& value )
    {
        if ( m_size == m_capacity )
            reserve( increaseCapacity() );

        if ( index == m_size )
        {
            void* ptr = static_cast<void*>( m_data + m_size );
            new ( ptr ) T( value );
            ++m_size;
            return index;
        }

        T inserted( value );
        new ( m_data + m_size ) T( std::move_if_noexcept( m_data[ m_size - 1 ] ) );
        int dead = m_size;
        try
        {
            for ( int i = m_size - 1; i > index; --i )
            {
                dead = i;
                m_data[ i ].~T();
                new ( m_data + i ) T( std::move_if_noexcept( m_data[ i - 1 ] ) );
            }
            dead = index;
            m_data[ index ].~T();
            new ( m_data + index ) T( std::move_if_noexcept( inserted ) );
        }
        catch ( ... )
        {
            for ( int i = m_size; i > dead; --i )
                m_data[ i ].~T();
            m_size = dead;
            throw;
        }

        ++m_size;
        return index;
    }

private:
    static constexpr int DEFAULT_CAPACITY = 8;
    T* m_data;
    int m_size;
    int m_capacity;

    friend class Iterator;
    friend class ConstIterator;
};

template< typename T >
void swap( Array<T>& lhs, Array<T>& rhs ) noexcept
{
    lhs.swap( rhs );
}
