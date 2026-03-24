#pragma once
#include<queue>
#include<string>
#include"connection.h"
#include<mutex>
#include<condition_variable>
#include<atomic>
#include<memory>
using namespace std;
class connectionpool
{
public:
	static connectionpool& getPool();
	connectionpool(const connectionpool&) = delete;
	connectionpool& operator=(const connectionpool&) = delete;

	shared_ptr<Connection>getConnection();
private:
	connectionpool();
	void ProduceCon();
	bool loadconfig();
	void ScanCon();


	queue<Connection*>conQue;
	mutex Quemtx;
	condition_variable cv;
	int MaxSize;
	int initSize;
	atomic_int currCnt;
	string _ip; // mysql的ip地址
	unsigned short _port; // mysql的端口号 3306
	string _username; // mysql登录用户名
	string _password; // mysql登录密码
	string _dbname; // 连接的数据库名称
	int MaxWaitTime;
	int connectionTimeOut;
};

