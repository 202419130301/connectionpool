#include "connectionpool.h"
#include"pch.h"
#include"public.h"

connectionpool& connectionpool::getPool()
{
	static connectionpool pool;
	return pool;
}
shared_ptr<Connection> connectionpool::getConnection()
{
	unique_lock<mutex>lock(Quemtx);
	while (conQue.empty())
	{
		if (cv_status::timeout == cv.wait_for(lock, chrono::milliseconds(connectionTimeOut)))
		{
			LOG("��ȡ���ӳ�ʱ");
			return nullptr;
		}
	}
	
	shared_ptr<Connection>p(conQue.front(), [&](Connection*c) {
		unique_lock<mutex>lck(Quemtx);
		c->refreshAliveTime();
		conQue.push(c);
		cv.notify_all();
		});
	conQue.pop();
	cv.notify_all();
	return p;
}
connectionpool::connectionpool()
{
	if (!loadconfig())
	{
		LOG("load config failed");
		return;
	}
	for (int i = 0; i < initSize; i++)
	{
		Connection* p = new Connection();
		if (!p->connect(_ip, _port, _username, _password, _dbname))
		{
			delete p;
			LOG("initial mysql connection failed");
			continue;
		}
		p->refreshAliveTime();
		conQue.push(p);
		currCnt++;
	}
	thread produce(bind(&connectionpool::ProduceCon, this));
	produce.detach();
	thread scanner(bind(&connectionpool::ScanCon, this));
	scanner.detach();
}

void connectionpool::ProduceCon()
{
	for (;;)
	{
		unique_lock<mutex>lock(Quemtx);
		cv.wait(lock, [&]() {
			return conQue.empty() && currCnt < MaxSize;
			});
		if (currCnt < MaxSize)
		{
			Connection* p = new Connection();
			if (!p->connect(_ip, _port, _username, _password, _dbname))
			{
				delete p;
				LOG("create mysql connection failed");
				continue;
			}
			p->refreshAliveTime();
			conQue.push(p);
			currCnt++;
		}
		cv.notify_all();
	}
}

bool connectionpool::loadconfig()
{
	FILE* p = nullptr;
	fopen_s(&p,"mysql.ini", "r");
	if (p == nullptr)
	{
		LOG("false");
		return false;
	}
	while (!feof(p))
	{
		char line[1024] = { 0 };
		fgets(line, 1024, p);
		string str = line;
		int idx = str.find('=', 0);
		if (idx ==-1)continue;
		int end = str.find('\n', idx);
		string key = str.substr(0, idx);
		string value = str.substr(idx+1,end-idx-1);
		if (key == "ip")
		{
			_ip = value;
		}
		else if (key == "port")
		{
			_port = atoi(value.c_str());
		}
		else if (key == "username")
		{
			_username = value;
		}
		else if (key == "password")
		{
			_password = value;
		}
		else if (key == "dbname")
		{
			_dbname = value;
		}
		else if (key == "initSize")
		{
			initSize = atoi(value.c_str());
		}
		else if (key == "MaxSize")
		{
			MaxSize = atoi(value.c_str());
		}
		else if (key == "MaxWaitTime")
		{
			MaxWaitTime = atoi(value.c_str());
		}
		else if (key == "connectionTimeOut")
		{
			connectionTimeOut = atoi(value.c_str());
		}
	}
	fclose(p);
	return true;
	
}

void connectionpool::ScanCon()
{
	for (;;)
	{
		this_thread::sleep_for(chrono::seconds(MaxWaitTime));
		unique_lock<mutex>lock(Quemtx);
		while (currCnt > initSize && !conQue.empty())
		{
			Connection* p = conQue.front();
			if (p->getAliveeTime() > (MaxWaitTime * 1000))
			{
				conQue.pop();
				currCnt--;
				delete p;
			}
			else break;

	}
	}

}
	
