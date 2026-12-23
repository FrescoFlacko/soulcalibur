/* @unit 8c244ad8-8c245064 @shc 5.1r08 -noextra -speed */
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Sint32 n;
    Uint32 globalIndex;
    Sint32 texerr;
    Sint32 gdferr;
    Sint32 gdstat;
} NJS_TEXERRSTAT;

extern void *_nj_file_ptr;
extern char *_nj_file_buffer_st;
extern Sint32 _nj_file_buffer_max_size;
extern Sint32 _nj_buffer_sect_size_;
extern Sint32 _nj_file_sect_ptr_;
extern Sint32 _nj_sect_max_size_;
extern Sint32 _nj_file_max_size_;
extern Sint32 _nj_file_byte_ptr_;
extern Sint32 _nj_buffer_byte_ptr_;
extern Sint32 _nj_buffer_r_byte_size_;
extern Sint32 _nj_buffer_read_flag_;
extern NJS_TEXERRSTAT _nj_texerr_;

extern void *gdFsOpen();
extern Sint32 gdFsGetFileSize();
extern void gdFsClose();
extern Sint32 gdFsSeek();
extern Sint32 gdFsRead();
extern Sint32 gdFsGetStat();
extern Sint32 gdFsGetErrStat();
extern void njMemCopy();

Sint32 njTexFopen(char *name)
{
    if ((_nj_file_ptr = gdFsOpen(name, 0)) == 0) {
        goto err;
    }
    if (gdFsGetFileSize(_nj_file_ptr, &_nj_file_max_size_) == 0) {
    err:
        _nj_texerr_.texerr = 2;
        return -2;
    }
    _nj_sect_max_size_ = (_nj_file_max_size_ + 2047) >> 11;
    _nj_file_sect_ptr_ = 0;
    _nj_file_byte_ptr_ = 0;
    _nj_buffer_byte_ptr_ = 0;
    _nj_buffer_r_byte_size_ = 0;
    _nj_buffer_read_flag_ = 0;
    return 0;
}

void njTexFclose(void)
{
    gdFsClose(_nj_file_ptr);
}

Sint32 njTexFread(char *buf, Uint32 size)
{
    void *fp;
    Uint32 done;
    Uint32 rest;
    Uint32 len;
    Sint32 sect;
    Sint32 cur;
    Sint32 sect_size;
    Sint32 count;
    Sint32 pos;
    Sint32 num;

    if (size == 0) {
        _nj_texerr_.texerr = 5;
        return -1;
    }
    pos = _nj_file_byte_ptr_;
    if (_nj_file_max_size_ < pos + size) {
        goto err;
    }
    sect = pos / (num = _nj_file_buffer_max_size);
    num *= sect;
    done = pos - num;
    cur = _nj_file_sect_ptr_;
    cur /= (sect_size = _nj_buffer_sect_size_);
    if (sect != cur || _nj_buffer_r_byte_size_ == 0) {
        sect = sect_size * sect;
        if (gdFsSeek(_nj_file_ptr, sect, 0) != 0) {
        err:
            _nj_texerr_.texerr = 5;
            return -1;
        } else if (gdFsRead(_nj_file_ptr, _nj_buffer_sect_size_, _nj_file_buffer_st) != 0) {
            _nj_texerr_.gdferr = gdFsGetStat(_nj_file_ptr);
            _nj_texerr_.gdstat = gdFsGetErrStat(_nj_file_ptr);
            _nj_texerr_.texerr = 5;
            return -1;
        }
        _nj_file_sect_ptr_ = sect;
    }
    if (done != _nj_buffer_byte_ptr_) {
        _nj_buffer_byte_ptr_ = done;
    }
    _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    if (_nj_buffer_r_byte_size_ >= size) {
        njMemCopy(buf, (Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_, size),
            _nj_buffer_byte_ptr_ += size;
        _nj_file_byte_ptr_ += size;
        _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    } else {
        done = 0;
        if (_nj_buffer_r_byte_size_ != 0) {
            njMemCopy(buf, (Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_,
                      _nj_buffer_r_byte_size_);
            done = _nj_buffer_r_byte_size_;
            _nj_file_byte_ptr_ += _nj_buffer_r_byte_size_;
        }
        if (size > done) {
            do {
                rest = size;
                rest -= done;
                count = _nj_buffer_sect_size_;
                fp = _nj_file_ptr;
                if (rest > _nj_file_buffer_max_size) {
                    num = rest / _nj_file_buffer_max_size;
                    if (gdFsRead(fp, count * num, (Uint32)buf + done) != 0) {
                        _nj_texerr_.gdferr = gdFsGetStat(_nj_file_ptr);
                        _nj_texerr_.gdstat = gdFsGetErrStat(_nj_file_ptr);
                        _nj_texerr_.texerr = 5;
                        return -1;
                    }
                    done += (len = _nj_file_buffer_max_size * num);
                    _nj_file_byte_ptr_ += len;
                    _nj_file_sect_ptr_ += _nj_buffer_sect_size_ * num;
                    _nj_buffer_byte_ptr_ = 0;
                } else {
                    num = rest;
                    if (gdFsRead(fp, count, _nj_file_buffer_st) != 0) {
                        _nj_texerr_.gdferr = gdFsGetStat(_nj_file_ptr);
                        _nj_texerr_.gdstat = gdFsGetErrStat(_nj_file_ptr);
                        _nj_texerr_.texerr = 5;
                        return -1;
                    }
                    njMemCopy(buf + done, _nj_file_buffer_st, num);
                    _nj_file_byte_ptr_ += num;
                    _nj_file_sect_ptr_ += _nj_buffer_sect_size_;
                    _nj_buffer_byte_ptr_ = num;
                    _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
                    done += num;
                }
                /* A label in the body keeps the loop out of the loop table. */
            next:;
            } while (size > done);
        }
    }
    return 1;
}

Sint32 njTexFread2(char *buf, Uint32 size)
{
    void *fp;
    Uint32 done;
    Uint32 rest;
    Uint32 len;
    Sint32 sect;
    Sint32 cur;
    Sint32 sect_size;
    Sint32 count;
    Sint32 pos;
    Sint32 num;

    if (size == 0) {
        _nj_texerr_.texerr = 5;
        return -1;
    }
    pos = _nj_file_byte_ptr_;
    if (_nj_file_max_size_ < pos + size) {
        goto err;
    }
    sect = pos / (num = _nj_file_buffer_max_size);
    num *= sect;
    done = pos - num;
    cur = _nj_file_sect_ptr_;
    cur /= (sect_size = _nj_buffer_sect_size_);
    if (sect != cur || _nj_buffer_r_byte_size_ == 0) {
        sect = sect_size * sect;
        if (gdFsSeek(_nj_file_ptr, sect, 0) != 0) {
        err:
            _nj_texerr_.texerr = 5;
            return -1;
        } else if (gdFsRead(_nj_file_ptr, _nj_buffer_sect_size_, _nj_file_buffer_st) != 0) {
            _nj_texerr_.gdferr = gdFsGetStat(_nj_file_ptr);
            _nj_texerr_.gdstat = gdFsGetErrStat(_nj_file_ptr);
            _nj_texerr_.texerr = 5;
            return -1;
        }
        _nj_file_sect_ptr_ = sect;
    }
    if (done != _nj_buffer_byte_ptr_) {
        _nj_buffer_byte_ptr_ = done;
    }
    _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    if (_nj_buffer_r_byte_size_ >= size) {
        njMemCopy(buf, (Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_, size),
            _nj_buffer_byte_ptr_ += size;
        _nj_file_byte_ptr_ += size;
        _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
    } else {
        done = 0;
        if (_nj_buffer_r_byte_size_ != 0) {
            njMemCopy(buf, (Uint32)_nj_file_buffer_st + _nj_buffer_byte_ptr_,
                      _nj_buffer_r_byte_size_);
            done = _nj_buffer_r_byte_size_;
            _nj_file_byte_ptr_ += _nj_buffer_r_byte_size_;
        }
        rest = size;
        rest -= done;
        if (rest >= _nj_file_max_size_ - _nj_file_byte_ptr_) {
            count = (rest + 2047) >> 11;
            gdFsRead(_nj_file_ptr, count, (Uint32)buf + done);
            len = count << 11;
            _nj_file_byte_ptr_ += len;
            _nj_file_sect_ptr_ = 0;
            _nj_buffer_byte_ptr_ = 0;
        } else if (size > done) {
            do {
                rest = size;
                rest -= done;
                count = _nj_buffer_sect_size_;
                fp = _nj_file_ptr;
                if (rest > _nj_file_buffer_max_size) {
                    num = rest / _nj_file_buffer_max_size;
                    if (gdFsRead(fp, count * num, (Uint32)buf + done) != 0) {
                        _nj_texerr_.gdferr = gdFsGetStat(_nj_file_ptr);
                        _nj_texerr_.gdstat = gdFsGetErrStat(_nj_file_ptr);
                        _nj_texerr_.texerr = 5;
                        return -1;
                    }
                    done += (len = _nj_file_buffer_max_size * num);
                    _nj_file_byte_ptr_ += len;
                    _nj_file_sect_ptr_ += _nj_buffer_sect_size_ * num;
                    _nj_buffer_byte_ptr_ = 0;
                } else {
                    num = rest;
                    if (gdFsRead(fp, count, _nj_file_buffer_st) != 0) {
                        _nj_texerr_.gdferr = gdFsGetStat(_nj_file_ptr);
                        _nj_texerr_.gdstat = gdFsGetErrStat(_nj_file_ptr);
                        _nj_texerr_.texerr = 5;
                        return -1;
                    }
                    njMemCopy(buf + done, _nj_file_buffer_st, num);
                    _nj_file_byte_ptr_ += num;
                    _nj_file_sect_ptr_ += _nj_buffer_sect_size_;
                    _nj_buffer_byte_ptr_ = num;
                    _nj_buffer_r_byte_size_ = _nj_file_buffer_max_size - _nj_buffer_byte_ptr_;
                    done += num;
                }
                /* A label in the body keeps the loop out of the loop table. */
            next:;
            } while (size > done);
        }
    }
    return 1;
}

void njTexFseek(Sint32 offset, Sint32 mode)
{
    switch (mode) {
    case 1:
        _nj_file_byte_ptr_ += offset;
        break;
    case 0:
        _nj_file_byte_ptr_ = offset;
        break;
    case 2:
        _nj_file_byte_ptr_ = _nj_file_max_size_ - offset;
        break;
    }
}
