#include "Log_Message.h"

struct utc_timer{
	utc_timer(){
		struct timeval tv;
		gettimeofday(&tv, NULL);
		_sys_acc_sec = tv.tv_sec;
		_sys_acc_min = _sys_acc_sec / 60;
		struct tm cur_tm;
		localtime_r((time_t*)&_sys_acc_sec, &cur_tm);
		year = cur_tm.tm_year + 1900;
		mon  = cur_tm.tm_mon + 1;
		day  = cur_tm.tm_mday;
		hour  = cur_tm.tm_hour;
		min  = cur_tm.tm_min;
		sec  = cur_tm.tm_sec;
		reset_utc_fmt();
	}

	uint64_t get_curr_time(int* p_msec = NULL){
		struct timeval tv;
		gettimeofday(&tv, NULL);
		if (p_msec){
			*p_msec = tv.tv_usec / 1000;
		}
		if ((uint32_t)tv.tv_sec != _sys_acc_sec){
			sec = tv.tv_sec % 60;
			_sys_acc_sec = tv.tv_sec;
			if (_sys_acc_sec / 60 != _sys_acc_min){
				_sys_acc_min = _sys_acc_sec / 60;
				struct tm cur_tm;
				localtime_r((time_t*)&_sys_acc_sec, &cur_tm);
				year = cur_tm.tm_year + 1900;
				mon  = cur_tm.tm_mon + 1;
				day  = cur_tm.tm_mday;
				hour = cur_tm.tm_hour;
				min  = cur_tm.tm_min;
				reset_utc_fmt();
			}else{
				reset_utc_fmt_sec();
			}
		}
		return tv.tv_sec;
	}

	int year, mon, day, hour, min, sec;
	char utc_fmt[20] = {0};

	private:
	void reset_utc_fmt(){
		snprintf(utc_fmt, 20, "%02d:%02d:%02d", hour, min, sec);
	}

	void reset_utc_fmt_sec(){
		snprintf(utc_fmt + 6, 3, "%02d", sec);
	}

	uint64_t _sys_acc_min;
	uint64_t _sys_acc_sec;
};

class cell_buffer{
	public:
		enum buffer_status{
			FREE,
			FULL,
		};

		cell_buffer(uint32_t len): status(FREE), prev(NULL), next(NULL), _total_len(len), _used_len(0){
			_data = new char[len];
			_data_bak = new char[len];
			if ((!_data) || (!_data_bak)){
				fprintf(stderr, "no space to allocate _data\n");
				exit(1);
			}
		}

		uint32_t avail_len() const { return _total_len - _used_len; }

		bool empty() const { return _used_len == 0; }

		void append(const char* log_line, uint32_t len){
			if (avail_len() < len){
				return ;
			}
			memcpy(_data + _used_len, log_line, len);
			_used_len += len;
		}

		void clear(){
			_used_len = 0;
			status = FREE;
		}

		void persist(FILE* fp){
			uint32_t wt_len = fwrite(_data, 1, _used_len, fp);
			if (wt_len != _used_len){
				fprintf(stderr, "write log to disk error, wt_len %u\n", wt_len);
			}
			memcpy(_data_bak, _data, _used_len);
			_data_bak[_used_len] = '\0';
			printf("%s",_data_bak);
		}

		buffer_status status;

		cell_buffer* prev;
		cell_buffer* next;

	private:
		cell_buffer(const cell_buffer&);
		cell_buffer& operator=(const cell_buffer&);

		uint32_t _total_len;
		uint32_t _used_len;
		char* _data;
		char* _data_bak;
};

class ring_log{
	public:
		static ring_log* ins(){
			pthread_once(&log_once, ring_log::init);
			return log_ins;
		}

		static void init(){
			while (!log_ins) log_ins = new ring_log();
		}

		void init_path(const char* log_dir, const char* prog_name);

		void persist();

		void try_append(char *log_line, uint64_t curr_sec, uint32_t len);
		void hex_append(const char* lvl, pid_t pid, const char* head, unsigned char *buffer, int buffer_len);

		ring_log();

		bool decis_file(int year, int mon, int day, int hour);

		ring_log(const ring_log&);
		const ring_log& operator=(const ring_log&);

		int _buff_cnt;

		cell_buffer* _curr_buf;
		cell_buffer* _prst_buf;

		cell_buffer* last_buf;

		FILE* _fp;
		pid_t _pid;
		int _year, _mon, _day, _hour, _log_cnt;
		char _log_dir[512];

		bool _env_ok;
		uint64_t _lst_lts;
		utc_timer _tm;

		static pthread_mutex_t log_mutex;
		static pthread_cond_t log_cond;

		static ring_log* log_ins;
		static pthread_once_t log_once;
};

pthread_mutex_t ring_log::log_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t ring_log::log_cond = PTHREAD_COND_INITIALIZER;

ring_log* ring_log::log_ins = NULL;
pthread_once_t ring_log::log_once = PTHREAD_ONCE_INIT;

ring_log::ring_log(): _buff_cnt(3), _curr_buf(NULL), _prst_buf(NULL), _fp(NULL), _log_cnt(0), _env_ok(false), _lst_lts(0), _tm(){
	cell_buffer* head = new cell_buffer(BUF_USE_LIMIT);
	if (!head){
		fprintf(stderr, "no space to allocate cell_buffer\n");
		exit(1);
	}
	cell_buffer* current;
	cell_buffer* prev = head;
	for (int i = 1;i < _buff_cnt; ++i){
		current = new cell_buffer(BUF_USE_LIMIT);
		if (!current){
			fprintf(stderr, "no space to allocate cell_buffer\n");
			exit(1);
		}
		current->prev = prev;
		prev->next = current;
		prev = current;
	}
	prev->next = head;
	head->prev = prev;

	_curr_buf = head;
	_prst_buf = head;

	_pid = syscall(__NR_gettid);
}

void* be_thdo(void __attribute__((unused)) *args){
	ring_log::ins()->persist();
	return NULL;
}
int Find_Directory_log(const char *dir_path){
	int num = 0;
	char *result;
	DIR *dir = NULL;
	struct dirent *entry;
	if((dir = opendir(dir_path)) == NULL){
		printf("Opedirn %s error : %s\n", dir_path, strerror(errno));
		return 0;
	}
	while((entry = readdir(dir)) != NULL)  {
		if((strcmp(entry->d_name, ".") == 0) || (strcmp(entry->d_name, "..") == 0)){
			continue;
		}
		result = strstr(entry->d_name, "log");
		if(result != NULL){
			num++;
		}
	}
	closedir(dir);
	return num;
}
int Delete_Directory(const char *dir_path){
	DIR *dir = NULL;
	char dir_name[512];

	struct dirent *entry;
	if((dir = opendir(dir_path)) == NULL){
		printf("Opedirn %s error : %s\n", dir_path, strerror(errno));
		return -1;
	}
	while((entry = readdir(dir)) != NULL)  {
		if((strcmp(entry->d_name, ".") == 0) || (strcmp(entry->d_name, "..") == 0)){
			continue;
		}
		memset(dir_name, 0, sizeof(dir_name));
		sprintf(dir_name, "%s/%s", dir_path, entry->d_name);
		remove(dir_name);
	}
	closedir(dir);
	remove(dir_path);
	return 0;
}
int Traverse_Delete_Directory(const char *dir_path, const char *format, int Retention_days){
	DIR *dir = NULL;
	char dir_name[288];
	struct stat st;
	struct dirent *entry;

	if((dir = opendir(dir_path)) == NULL){
		printf("Opedir %s error : %s\n", dir_path, strerror(errno));
		return -1;
	}

	size_t Len = strlen(format);
	time_t localtime = time(NULL);
	long int Retention_times = Retention_days * 24 * 60 * 60;

	while((entry=readdir(dir)) != NULL)  {
		if((strcmp(entry->d_name, ".") == 0) || (strcmp(entry->d_name, "..") == 0)
					|| (entry->d_type != DT_DIR) || (strlen(entry->d_name) != Len)){
			continue;
		}
		/**检查文件最后修改时间**/
		memset(dir_name, 0, sizeof(dir_name));
		sprintf(dir_name, "%s/%s", dir_path, entry->d_name);
		if(stat(dir_name, &st) != -1){
			if(localtime - st.st_mtime > Retention_times){
				Delete_Directory(dir_name);
				printf("Delete log directory from %d days ago : %s\n", Retention_days, entry->d_name);
			}
		}
	}

	closedir(dir);
	return 0;
}
void Log_Init(const char* log_dir, const char* prog_name){
	ring_log::ins()->init_path(log_dir, prog_name);
	pthread_t tid;
	pthread_create(&tid, NULL, be_thdo, NULL);
	pthread_detach(tid);
	log_message(INFO, "==================================LOG INIT====================================");
}

void ring_log::init_path(const char* log_dir, const char* prog_name){
	pthread_mutex_lock(&log_mutex);
	strncpy(_log_dir, log_dir, 512);


	mkdir(log_dir, 0777);
	sprintf(_log_dir, "%s/%s", log_dir, prog_name);
	mkdir(_log_dir, 0777);

	if (access(_log_dir, F_OK | W_OK) == -1){
		fprintf(stderr, "logdir: %s error: %s\n", _log_dir, strerror(errno));
	}
	else{
		_env_ok = true;
	}

	pthread_mutex_unlock(&log_mutex);
}

void ring_log::persist(){
	while (true){
		pthread_mutex_lock(&log_mutex);
		if (_prst_buf->status == cell_buffer::FREE){
			struct timespec tsp;
			struct timeval now;
			gettimeofday(&now, NULL);
			tsp.tv_sec = now.tv_sec;
			tsp.tv_nsec = now.tv_usec * 1000;
			tsp.tv_sec += BUFF_WAIT_TIME;
			pthread_cond_timedwait(&log_cond, &log_mutex, &tsp);
		}
		if (_prst_buf->empty()){
			pthread_mutex_unlock(&log_mutex);
			continue;
		}

		if (_prst_buf->status == cell_buffer::FREE){
			assert(_curr_buf == _prst_buf);
			_curr_buf->status = cell_buffer::FULL;
			_curr_buf = _curr_buf->next;
		}

		int year = _tm.year, mon = _tm.mon, day = _tm.day, hour = _tm.hour;
		pthread_mutex_unlock(&log_mutex);

		if (!decis_file(year, mon, day, hour)){
			continue;
		}
		_prst_buf->persist(_fp);
		fflush(_fp);

		pthread_mutex_lock(&log_mutex);
		_prst_buf->clear();
		_prst_buf = _prst_buf->next;
		pthread_mutex_unlock(&log_mutex);
	}
}
void ring_log::try_append(char *log_line, uint64_t curr_sec, uint32_t len){
	_lst_lts = 0;
	bool tell_back = false;

	pthread_mutex_lock(&log_mutex);
	if (_curr_buf->status == cell_buffer::FREE && _curr_buf->avail_len() >= len){
		_curr_buf->append(log_line, len);
	}
	else{
		if (_curr_buf->status == cell_buffer::FREE){
			_curr_buf->status = cell_buffer::FULL;
			cell_buffer* next_buf = _curr_buf->next;
			tell_back = true;

			if (next_buf->status == cell_buffer::FULL){
				if (BUF_USE_LIMIT * (_buff_cnt + 1) > MEM_USE_LIMIT){
					fprintf(stderr, "no more log space can use\n");
					_curr_buf = next_buf;
					_lst_lts = curr_sec;
				}
				else{
					cell_buffer* new_buffer = new cell_buffer(BUF_USE_LIMIT);
					_buff_cnt += 1;
					new_buffer->prev = _curr_buf;
					_curr_buf->next = new_buffer;
					new_buffer->next = next_buf;
					next_buf->prev = new_buffer;
					_curr_buf = new_buffer;
				}
			}
			else{
				_curr_buf = next_buf;
			}
			if (!_lst_lts){
				_curr_buf->append(log_line, len);
			}
		}else{
			_lst_lts = curr_sec;
		}
	}
	pthread_mutex_unlock(&log_mutex);
	if (tell_back){
		pthread_cond_signal(&log_cond);
	}
}
void log_try_append(const char *lvl, const char* format, ...){
	int ms;
	uint64_t curr_sec = ring_log::ins()->_tm.get_curr_time(&ms);
	if (ring_log::ins()->_lst_lts && curr_sec - ring_log::ins()->_lst_lts < RELOG_THRESOLD){
		return ;
	}
	char log_line[LOG_LEN_LIMIT];
	int prev_len = snprintf(log_line, LOG_LEN_LIMIT, "%s[%s.%03d]", lvl, ring_log::ins()->_tm.utc_fmt, ms);

	va_list arg_ptr;
	va_start(arg_ptr, format);
	int main_len = vsnprintf(log_line + prev_len, LOG_LEN_LIMIT - prev_len, format, arg_ptr);
	va_end(arg_ptr);

	int len = prev_len + main_len;

	ring_log::ins()->try_append(log_line, curr_sec, len);
}

void ring_log::hex_append(const char* lvl, pid_t pid, const char* head, unsigned char *buffer, int buffer_len){
	int ms;
	uint64_t curr_sec = _tm.get_curr_time(&ms);
	if (_lst_lts && curr_sec - _lst_lts < RELOG_THRESOLD){
		return ;
	}

	char log_line[LOG_LEN_LIMIT];
	int prev_len = snprintf(log_line, LOG_LEN_LIMIT, "%s[%s.%03d]", lvl, _tm.utc_fmt, ms);

	int pos;
	char buf[buffer_len * 3 + 1];
	for(pos = 0; pos < buffer_len; pos++){
		sprintf(buf + (pos * 3), " %02X", buffer[pos]);
	}

	buf[buffer_len * 3] = '\0';
	int main_len = snprintf(log_line + prev_len, LOG_LEN_LIMIT - prev_len, "[%u]%s%s\n", pid, head, buf);

	_lst_lts = 0;
	bool tell_back = false;
	uint32_t len = prev_len + main_len;

	pthread_mutex_lock(&log_mutex);
	if (_curr_buf->status == cell_buffer::FREE && _curr_buf->avail_len() >= len){
		_curr_buf->append(log_line, len);
	}
	else{
		if (_curr_buf->status == cell_buffer::FREE){
			_curr_buf->status = cell_buffer::FULL;
			cell_buffer* next_buf = _curr_buf->next;
			tell_back = true;

			if (next_buf->status == cell_buffer::FULL){
				if (BUF_USE_LIMIT * (_buff_cnt + 1) > MEM_USE_LIMIT){
					fprintf(stderr, "no more log space can use\n");
					_curr_buf = next_buf;
					_lst_lts = curr_sec;
				}else{
					cell_buffer* new_buffer = new cell_buffer(BUF_USE_LIMIT);
					_buff_cnt += 1;
					new_buffer->prev = _curr_buf;
					_curr_buf->next = new_buffer;
					new_buffer->next = next_buf;
					next_buf->prev = new_buffer;
					_curr_buf = new_buffer;
				}
			}else{
				_curr_buf = next_buf;
			}
			if (!_lst_lts){
				_curr_buf->append(log_line, len);
			}
		}
		else{
			_lst_lts = curr_sec;
		}
	}
	pthread_mutex_unlock(&log_mutex);
	if (tell_back){
		pthread_cond_signal(&log_cond);
	}
}
void hex_try_append(const char* lvl, pid_t pid, const char* head, unsigned char *buffer, int buffer_len){
	ring_log::ins()->hex_append(lvl, pid, head, buffer, buffer_len);
}

bool ring_log::decis_file(int year, int mon, int day, int hour){
	if (!_env_ok){
		if (_fp){
			fclose(_fp);
		}
		_fp = fopen("/dev/null", "w");
		return _fp != NULL;
	}
	if (!_fp){
		_year = year, _mon = mon, _day = day, _hour = hour;
		char log_path[1024] = {};
		char Log_Dir[600] = {};
		sprintf(Log_Dir, "%s/%04d-%02d-%02d", _log_dir, _year, _mon, _day);

		mkdir(Log_Dir, 0777);

		sprintf(log_path, "%s/%04d-%02d-%02d_%02d.log", Log_Dir, _year, _mon, _day, _hour);

		_fp = fopen(log_path, "a");
	}
	else if ((_year * _mon *_day) != (year * mon * day)){
		fclose(_fp);
		char log_path[1024] = {};
		char Log_Dir[600] = {};
		_year = year, _mon = mon, _day = day, _hour = hour;
		sprintf(Log_Dir, "%s/%04d-%02d-%02d", _log_dir, _year, _mon, _day);
		Traverse_Delete_Directory(_log_dir, "xxxx-xx-xx", LOG_RETENTION_DAYS);

		mkdir(Log_Dir, 0777);

		sprintf(log_path, "%s/%04d-%02d-%02d_%02d.log", Log_Dir, _year, _mon, _day, _hour);

		_fp = fopen(log_path, "a");
	}
	else if (ftell(_fp) >= LOG_USE_LIMIT){
		fclose(_fp);
		char new_path[1024] = {};
		char Log_Dir[600] = {};
		sprintf(Log_Dir, "%s/%04d-%02d-%02d", _log_dir, _year, _mon, _day);

		mkdir(Log_Dir, 0777);

		sprintf(new_path, "%s/%04d-%02d-%02d_%02d.log", Log_Dir, _year, _mon, _day, _hour);

		_fp = fopen(new_path, "a");
	}
	return _fp != NULL;
}

