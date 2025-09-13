#include<iostream>
//#include<vector>
using namespace std;
class Test
{
public:
	Test(int a) { cout << "Test(int)" << endl; }
	~Test() { cout << "~Test()" << endl; }
	Test(int a, int b) { cout << "Test(int,int)" << endl; }
	Test(const Test&) { cout << "Test(const Test&)" << endl; }
	Test(Test&&) { cout << "Test(Test&&)" << endl; }
};
template<typename T>
class myallocator {
public:
	T* allocate(size_t size)
	{
		return (T*)malloc(size);
	}
	void deallocate(T* p)
	{
		free(p);
	}
	template<typename... Ty>
	void construct(T* p, Ty&&... args)
	{

		new (p) T(std::forward<Ty>(args)...);
	}
	void destroy(T* p)
	{
		p->~T();
	}
private:

};
template<typename T, typename alloc = myallocator<T>>
class vector
{
public:
	vector(int size = 1)
		:_size(size)
	{
		_first = (T*)allocator.allocate(size * sizeof(T));
		_last = _first;
		_end = _first + _size;
	}
	~vector()
	{
		for (T* p = _first; p != _last; ++p)
		{
			allocator.destroy(p);
		}
		allocator.deallocate(_first);
	}
	vector(const vector<T>& src)
		:_size(src._size)
	{
		_first = (T*)allocator.allocate(sizeof(T) * src._size);
		int length = src._last - src._first;
		_last = _first + length;
		for (int i = 0; i < length; i++)
		{
			allocator.construct(_first + i, src._first[i]);
		}
		_end = _first + _size;
	}
	vector(vector<T>&& src)
		:_first(src._first)
		, _last(src._last)
		, _end(src._end)
		, _size(src._size)
	{
		src._first = nullptr;
		src._last = nullptr;
		src._end = nullptr;
	}
	vector<T>& operator=(const vector<T>& src)
	{
		//防止自赋值
		if (this == &src)
		{
			return *this;
		}
		//有效元素析构，释放开辟的数组空间
		for (T* p = _first; p != _last; ++p)
		{
			allocator.destroy(p);
		}
		allocator.deallocate(_first);
		//重新构造
		_size = src._size;
		_first = (T*)allocator.allocate(sizeof(T) * src._size);
		int length = src._last - src._first;
		_last = _first + length;
		for (int i = 0; i < length; i++)
		{
			allocator.construct(_first + i, src._first[i]);
		}
		_end = _first + _size;
		return *this;
	}
	vector<T>& operator=(vector<T>&& src)
	{
		//防止自赋值
		if (this == &src)
		{
			return *this;
		}
		//有效元素析构，释放开辟的数组空间
		for (T* p = _first; p != _last; ++p)//析构到_last
		{
			allocator.destroy(p);
		}
		allocator.deallocate(_first);
		_first = src._first;
		_last = src._last;
		_end = src._end;
		_size = src._size;
		src._first = nullptr;
		src._last = nullptr;
		src._end = nullptr;
		return *this;
	}
	template<typename Ty>
	void push_back(Ty&& val)
	{
		if (full())
		{
			expand();
		}
		allocator.construct(_last, std::forward<Ty>(val));
		_last++;//_last记得更新
	}
	bool full() { return _last == _end; }
	void expand()
	{
		T* temp = allocator.allocate(2 * _size * sizeof(T));//开辟空间容易出错
		int length = _last - _first;
		for (int i = 0; i < length; i++)
		{
			allocator.construct(temp + i, std::move(_first[i]));
		}
		//释放之前的空间
		for (T* p = _first; p != _last; ++p)//应该析构到_last
		{
			allocator.destroy(p);
		}
		allocator.deallocate(_first);
		_first = temp;
		_last = temp + length;
		_end = temp + 2 * _size;
		_size = 2 * _size;
	}
	void reserve(size_t new_size)
	{
		if (new_size < _size)
		{
			return;
		}
		T* temp = allocator.allocate(new_size * sizeof(T));
		int length = _last - _first;
		for (int i = 0; i < length; i++)
		{
			allocator.construct(temp + i, std::move(_first[i]));
		}
		for (T* p = _first; p != _last; ++p)
		{
			allocator.destroy(p);//旧内存里面的对象先析构
		}
		allocator.deallocate(_first);//需要释放原来开辟的内存空间
		_first = temp;
		temp = nullptr;
		_size = new_size;
		_last = _first + length;
		_end = _first + _size;

	}
	/*
	1.引用折叠 实参：左值Test& +&& -》Test&
	右值Test&&+&&->Test&& 根据实参传入的类型，是动态可变的
	*/
	template<typename ...Types>
	void emplace_back(Types&&...args)
	{
		if (full())
		{
			expand();
		}//判满和扩容
		//不管是左值引用，右值引用变量，它本身是个左值，传递的过程中
		allocator.construct(_last, std::forward<Types>(args)...);
		_last++;
	}
private:
	T* _first;
	T* _last;//最后一个元素的后继位置
	T* _end;
	int _size;
	alloc allocator;
};
int main()
{
	Test t1(10);
	vector<Test>v;
	v.reserve(100);//避免扩容
	cout << "--------------" << endl;
	//直接插入对象，两个是没有区别的
	v.push_back(t1);
	v.emplace_back(t1);
	cout << "---------" << endl;
	v.push_back(Test(20));
	v.emplace_back(Test(20));
	cout << "-------" << endl;
	//给emplace传入Test对象构造所需要的参数，直接在容器底层构造对象即可
	v.emplace_back(20);
	v.emplace_back(30, 40);
	cout << "---------------" << endl;
	/*
	map<int,string>m;
	m.insert(make_pair(10,"zhang san")<<endl; //这个需要构造pair临时对象
	m.emplace(10,"zhang san")<<endl;//在map底层直接调用构造函数，没有临时对象产生
	*/

}