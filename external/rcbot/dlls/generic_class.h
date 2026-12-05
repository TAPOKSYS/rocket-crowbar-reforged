/*
 *    This file is part of RCBot.
 *
 *    RCBot by Paul Murphy adapted from botman's template 3.
 *
 *    RCBot is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    RCBot is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with RCBot; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */
 /****************************************************
  * RCBOT Generic Classes                            *
  *                                                  *
  * Code by : Paul Murphy {paul.murphy@ntlworld.com} *
  *                       {cheeseh@rcbot.net}        *
  *                                                  *
  ****************************************************
  *
  * Copyright (c) 2003 Paul M'(cheeseh@rcbot.net/paul.murphy@ntlworld.com)
  * If using any of these components please keep this tag
  *
  ****************************************************
 */

#ifndef __RCBOT_GENERIC_CLASS__
#define __RCBOT_GENERIC_CLASS__

#include <cassert>
#include <limits>
#include <stdexcept>
#include <vector>

#undef max

void DebugMessage(int iDebugLevel, edict_t* pEntity, int errorlevel, const char* fmt, ...);
void BotMessage(edict_t* pEntity, int errorlevel, const char* fmt, ...);
void BugMessage(edict_t* pEntity, const char* fmt, ...);

template <class T>
class dataNode
{
public:
	dataNode() : m_NodeData()
	{
		m_Next = NULL;
	}

	void _delete()
	{
		m_Next = NULL;
	}






	T m_NodeData;
	dataNode<T>* m_Next;
};

template <class T>
class dataQueue
{
public:
	dataQueue()
	{
		this->Init();
	}





	void _delete()
	{
		this->Destroy();
	}

	void Init()
	{
		m_Head = NULL;
		m_Tail = NULL;
	}












	void Destroy()
	{
		while (m_Head)
		{
			dataNode<T>* tempNode = m_Head;

			m_Head = m_Head->m_Next;

			tempNode->_delete();
			delete tempNode;

			tempNode = NULL;
		}

		m_Tail = NULL;
	}

	bool IsEmpty()
	{
		return ((m_Head == nullptr) || (m_Tail == nullptr));
	}

	void AddFront(const T& pObj)
	{
		dataNode<T>* newNode = new dataNode<T>;

		newNode->m_NodeData = pObj;

		if (m_Head == nullptr)
		{
			m_Tail = newNode;
			m_Head = newNode;
		}
		else
		{
			newNode->m_Next = m_Head;
			m_Head = newNode;
		}
	}

	void Add(const T& pObj)
	{
		dataNode<T>* newNode = new dataNode<T>;
		newNode->m_NodeData = pObj;

		if (IsEmpty())
		{

			m_Head = newNode;
			m_Tail = newNode;
		}
		else
		{
			m_Tail->m_Next = newNode;
			m_Tail = newNode;
		}
	}

	T GetFrontInfo()
	{
		return m_Head->m_NodeData;
	}

	T* GetFrontPointer()
	{
		if (m_Head == nullptr)
			return nullptr;

		return &m_Head->m_NodeData;
	}

	T ChooseFrom()
	{
		T* l_pTemp;

		try
		{
			l_pTemp = &m_Head->m_NodeData;

			m_Head = m_Head->m_Next;
		}

		catch (...)
		{
			BugMessage(nullptr, "Bad pointer in queue, (Resetting queue) Memory may have been lost");

			m_Head = NULL;
			m_Tail = NULL;
			return T();
		}

		return *l_pTemp;
	}

	T* ChoosePointerFrom()
	{
		T* l_pTemp;

		try
		{
			l_pTemp = &m_Head->m_NodeData;

			m_Head = m_Head->m_Next;
		}

		catch (...)
		{
			BugMessage(nullptr, "Bad pointer in queue, (Resetting tasks) Memory may have been lost");

			m_Head = NULL;
			m_Tail = NULL;
			return nullptr;
		}

		return l_pTemp;
	}

	void RemoveFront()
	{
		if (m_Head == nullptr)
		{
			m_Tail = NULL;
			return;
		}

		try
		{
			dataNode<T>* tempNode = m_Head;

			if (m_Tail == m_Head)
			{
				m_Tail = NULL;
				m_Head = NULL;
			}
			else
				m_Head = m_Head->m_Next;

			tempNode->_delete();
			delete tempNode;
		}

		catch (...)
		{
			m_Head = NULL;
			m_Tail = NULL;

			BugMessage(nullptr, "Bad pointer in queue, (Resetting queue) Memory may have been lost");
		}
	}




















	bool IsMember(const T& pObj)
	{
		dataNode<T>* tempNode = m_Head;

		while (tempNode)
		{
			if (tempNode->m_NodeData == pObj)
			{
				tempNode = NULL;

				return true;
			}

			tempNode = tempNode->m_Next;
		}

		return false;
	}





























	bool Remove(const T& pObj)
	{
		dataNode<T>* tempNode = m_Head;

		if (m_Head == nullptr)
			return false;

		if (m_Head->m_NodeData == pObj)
		{
			if (m_Head == m_Tail)
			{
				m_Tail = NULL;
				m_Head = NULL;
			}
			else
			{
				m_Head = m_Head->m_Next;
			}

			tempNode->_delete();
			delete tempNode;

			tempNode = NULL;

			return true;
		}

		while (tempNode && tempNode->m_Next)
		{
			if (tempNode->m_Next->m_NodeData == pObj)
			{
				dataNode<T>* deleteNode = tempNode->m_Next;

				if (deleteNode == m_Tail)
				{
					m_Tail = tempNode;
					tempNode->m_Next = NULL;
				}
				else
					tempNode->m_Next = deleteNode->m_Next;

				delete deleteNode;

				tempNode = NULL;
				deleteNode = NULL;

				return true;
			}

			tempNode = tempNode->m_Next;
		}

		return false;
	}

	bool RemoveByPointer(const T* pObj)
	{
		dataNode<T>* tempNode = m_Head;

		if (m_Head == nullptr)
			return false;

		if (&m_Head->m_NodeData == pObj)
		{
			if (m_Head != m_Tail)
			{
				m_Head = m_Head->m_Next;
			}
			else
			{
				m_Head = NULL;
				m_Tail = NULL;
			}

			delete tempNode;
			tempNode = NULL;

			return true;
		}

		while (tempNode && tempNode->m_Next)
		{
			if (&tempNode->m_Next->m_NodeData == pObj)
			{
				dataNode<T>* deleteNode = tempNode->m_Next;

				if (deleteNode == m_Tail)
				{
					m_Tail = tempNode;
					tempNode->m_Next = NULL;
				}
				else
					tempNode->m_Next = deleteNode->m_Next;

				deleteNode->_delete();
				delete deleteNode;

				tempNode = NULL;
				deleteNode = NULL;

				return true;
			}

			tempNode = tempNode->m_Next;
		}

		return false;
	}









































private:

	dataNode<T>* m_Head;
	dataNode<T>* m_Tail;
};

template <class T>
class dataStack
{
public:

	void Init()
	{
		m_Head = NULL;
	}

	dataStack()
	{
		Init();
	}







	void _delete()
	{
		this->Destroy();
	}

	bool IsMember(const T& pObj)
	{
		dataNode<T>* tempNode = m_Head;

		while (tempNode)
		{
			if (tempNode->m_NodeData == pObj)
			{
				tempNode = NULL;
				return true;
			}

			tempNode = tempNode->m_Next;
		}

		return false;
	}

	bool RemoveByPointer(const T* pObj)
	{
		dataNode<T>* tempNode = m_Head;

		if (m_Head == nullptr)
			return false;

		if (&m_Head->m_NodeData == pObj)
		{
			m_Head = m_Head->m_Next;

			delete tempNode;

			return true;
		}

		while (tempNode && tempNode->m_Next)
		{
			if (&tempNode->m_Next->m_NodeData == pObj)
			{
				dataNode<T>* deleteNode = tempNode->m_Next;

				tempNode->m_Next = tempNode->m_Next->m_Next;

				delete deleteNode;

				tempNode = NULL;
				deleteNode = NULL;

				return true;
			}

			tempNode = tempNode->m_Next;
		}

		return false;
	}

	bool Remove(const T& pObj)
	{
		dataNode<T>* tempNode = m_Head;

		if (m_Head == nullptr)
			return false;

		if (m_Head->m_NodeData == pObj)
		{
			m_Head = m_Head->m_Next;

			delete tempNode;

			return true;
		}

		while (tempNode && tempNode->m_Next)
		{
			if (tempNode->m_Next->m_NodeData == pObj)
			{
				dataNode<T>* deleteNode = tempNode->m_Next;

				tempNode->m_Next = tempNode->m_Next->m_Next;

				delete deleteNode;

				tempNode = NULL;
				deleteNode = NULL;

				return true;
			}

			tempNode = tempNode->m_Next;
		}

		return false;
	}

	void Destroy()
	{
		while (m_Head)
		{
			dataNode<T>* tempNode = m_Head;

			m_Head = m_Head->m_Next;

			tempNode->_delete();
			delete tempNode;

			tempNode = NULL;
		}
	}

	bool IsEmpty()
	{
		return (m_Head == nullptr);
	}

	void Push(const T& pObj)
	{
		dataNode<T>* newNode = new dataNode<T>;

		newNode->m_NodeData = pObj;
		newNode->m_Next = m_Head;

		m_Head = newNode;
	}

	T Pop()
	{
		dataNode<T>* tempNode = m_Head;

		T returnData = tempNode->m_NodeData;

		m_Head = m_Head->m_Next;
		delete tempNode;

		return returnData;
	}

	T ChooseFromStack()
	{
		T* l_pTemp;

		try
		{
			l_pTemp = &m_Head->m_NodeData;

			m_Head = m_Head->m_Next;
		}

		catch (...)
		{
			BugMessage(nullptr, "Bad pointer in stack, (Resetting tasks) Memory may have been lost");

			m_Head = NULL;
			return T();
		}

		return *l_pTemp;
	}

	T* ChoosePointerFromStack()
	{
		T* l_pTemp;

		try
		{
			l_pTemp = &m_Head->m_NodeData;

			m_Head = m_Head->m_Next;
		}

		catch (...)
		{
			BugMessage(nullptr, "Bad pointer in stack, (Resetting tasks) Memory may have been lost");

			m_Head = NULL;
			return nullptr;
		}

		return l_pTemp;
	}

	T* GetHeadInfoPointer()
	{
		if (m_Head)
		{
			return &m_Head->m_NodeData;
		}

		return nullptr;
	}

private:

	dataNode<T>* m_Head;
};












































































































template <class T>
class dataUnconstArray
{
public:

	dataUnconstArray()
	{
		this->Init();
	}

	~dataUnconstArray()
	{
		this->Clear();
	}

	int Size() const
	{
		return size;
	}

	void RemoveByIndex(const int index)
	{
		if (index < 0 || static_cast<unsigned>(index) >= size)
			return;

		for (unsigned i = static_cast<unsigned>(index); i + 1 < size; i++)
			buffer[i] = buffer[i + 1];

		size--;
	}

	int GetBestNode(bool (*CompareFunction)(T a, T b))
	{
		int index = 0;
		T best = buffer[0];

		for (unsigned i = 1; i < size; i++)
		{
			if (CompareFunction(buffer[i], best))
			{
				best = buffer[i];
				index = i;
			}
		}

		return index;
	}

	void Remove(const T& obj)
	{
		for (unsigned i = 0; i < size; i++)
		{
			if (buffer[i] == obj)
			{
				RemoveByIndex(i);
				return;
			}
		}
	}

	void RemoveByPointer(T* obj)
	{
		for (unsigned i = 0; i < size; i++)
		{
			if (&buffer[i] == obj)
			{
				RemoveByIndex(i);
				return;
			}
		}
	}

	void Destroy()
	{
			delete[] buffer;

		Init();
	}

	void Init()
	{
		size = 0;
		capacity = 0;
		buffer = 0;
	}

	bool IsEmpty() const
	{
		return size == 0;
	}

	void Clear()
	{
		this->Destroy();
		this->Init();
	}

	T Random()
	{
		const int idx = RANDOM_LONG(0, static_cast<int>(size) - 1);
		return buffer[idx];
	}

    void Add(const T& pObj)  
    {  
        size++;  

        if (size > capacity)  
        {  
            if (capacity == 0)  
                capacity = 1;  
            else  
                capacity *= 2;  

            T* new_buffer = new T[capacity];  

            if (buffer != nullptr)  
            {  
				for (unsigned i = 0; i < size - 1 && i < capacity; i++)
                {  
                    new_buffer[i] = buffer[i];  
                }  
                delete[] buffer;  
            }  
            buffer = new_buffer;  
        }  
        buffer[size - 1] = pObj;  
    }

	T ReturnValueFromIndex(int iIndex)
	{
		return buffer[iIndex];
	}

	T* ReturnPointerFromIndex(int iIndex)
	{
		return &(buffer[iIndex]);
	}

	T& operator [] (int iIndex)
	{
		if (iIndex >= Size() || iIndex < 0)
		{
			BotMessage(nullptr, 0, "[RCBOT] dataUnconstarray[] Array exception: index out of bounds");
		}
		return (buffer[iIndex]);
	}

	unsigned getExistingIndex(const T& obj)
	{
		for (unsigned i = 0; i < size; i++)
		{
			if (buffer[i] == obj)
				return i;
		}
		return std::numeric_limits<unsigned>::max();
	}

	T* getExisting(const T& Obj)
	{
		for (unsigned i = 0; i < size; i++)
		{
			if (buffer[i] == Obj)
				return &(buffer[i]);
		}

		return nullptr;
	}

	bool IsMember(T Obj)
	{
		for (unsigned i = 0; i < size; i++)
		{
			if (buffer[i] == Obj)
				return true;
		}

		return false;
	}
private:
	T* buffer;
	unsigned capacity;
	unsigned size;
};















































#endif