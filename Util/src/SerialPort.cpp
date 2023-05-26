
#include <XAssets/Util/SerialPort.h>
#include <errno.h>  // Error integer and strerror() function
#include <errno.h>
#include <fcntl.h>  // Contains file controls like O_RDWR
#include <memory.h>
#include <poll.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <termios.h>  // Contains POSIX terminal control definitions
#include <unistd.h>   // write(), read(), close()

#include <thread>

namespace xassets {

namespace util {

SerialPort::SerialPort(const string &name)
    : baudrate(1200), readTimeout(100), fdSp(-1) {
  portName = name;
}

SerialPort::~SerialPort() {
  if (fdSp > 0) {
    close(fdSp);
  }
}

int SerialPort::Open() {
  if (fdSp > 0) return 0;

  fdSp = open(portName.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
  if (fdSp < 0) {
    return -1;
  }
  struct termios options;
  memset(&options, 0, sizeof(options));

  if (tcgetattr(fdSp, &options) != 0) {
    return -2;
  }
  // set up raw mode / no echo / binary
  cfmakeraw(&options); /*see man page */
  // TODO
  options.c_cflag |= (tcflag_t)(CLOCAL | CREAD);
  options.c_lflag &= (tcflag_t) ~(ICANON | ECHO | ECHOE | ECHOK | ECHONL |
                                  ISIG | IEXTEN);  //|ECHOPRT
  options.c_oflag &= (tcflag_t) ~(OPOST);
  options.c_iflag &= (tcflag_t) ~(INLCR | IGNCR | ICRNL | IGNBRK);
#ifdef IUCLC
  options.c_iflag &= (tcflag_t)~IUCLC;
#endif
#ifdef PARMRK
  options.c_iflag &= (tcflag_t)~PARMRK;
#endif
  // setup baud rate
  bool custom_baud = false;

  options.c_cc[VTIME] = 0;  // Wait for up to 1s (10 deciseconds), returning as
                            // soon as any data is received.
  options.c_cc[VMIN] = 0;

  // Set in/out baud rate to be 9600
  switch (baudrate) {
    case 1200:
      cfsetispeed(&options, B1200);
      cfsetospeed(&options, B1200);
      break;
    case 2400:
      cfsetispeed(&options, B2400);
      cfsetospeed(&options, B2400);
      break;
    case 4800:
      cfsetispeed(&options, B4800);
      cfsetospeed(&options, B4800);
      break;
    case 9600:
      cfsetispeed(&options, B9600);
      cfsetospeed(&options, B9600);
      break;
    case 19200:
      cfsetispeed(&options, B19200);
      cfsetospeed(&options, B19200);
      break;
    case 38400:
      cfsetispeed(&options, B38400);
      cfsetospeed(&options, B38400);
      break;
    case 57600:
      cfsetispeed(&options, B57600);
      cfsetospeed(&options, B57600);
      break;
    case 115200:
      cfsetispeed(&options, B115200);
      cfsetospeed(&options, B115200);
      break;
    default:
      break;
  }

  if (tcsetattr(fdSp, TCSANOW, &options) != 0) {
    return -3;
  }
  return 0;
}

int SerialPort::Close() {
  if (fdSp >= 0) {
    close(fdSp);
    fdSp = -1;
  }

  return 0;
}

int SerialPort::SetBaudRate(int baudrate) {
  if (fdSp < 0) {
    this->baudrate = baudrate;
    return 0;
  }
  struct termios tty;
  memset(&tty, 0, sizeof(tty));

  if (tcgetattr(fdSp, &tty) != 0) {
    return -2;
  }
  this->baudrate = baudrate;
  // Set in/out baud rate to be 9600
  switch (baudrate) {
    case 1200:
      cfsetispeed(&tty, B1200);
      cfsetospeed(&tty, B1200);
      break;
    case 2400:
      cfsetispeed(&tty, B2400);
      cfsetospeed(&tty, B2400);
      break;
    case 4800:
      cfsetispeed(&tty, B4800);
      cfsetospeed(&tty, B4800);
      break;
    case 9600:
      cfsetispeed(&tty, B9600);
      cfsetospeed(&tty, B9600);
      break;
    case 19200:
      cfsetispeed(&tty, B19200);
      cfsetospeed(&tty, B19200);
      break;
    case 38400:
      cfsetispeed(&tty, B38400);
      cfsetospeed(&tty, B38400);
      break;
    case 57600:
      cfsetispeed(&tty, B57600);
      cfsetospeed(&tty, B57600);
      break;
    case 115200:
      cfsetispeed(&tty, B115200);
      cfsetospeed(&tty, B115200);
      break;
    default:
      break;
  }

  if (tcsetattr(fdSp, TCSANOW, &tty) != 0) {
    return -3;
  }
  return 0;
}

int SerialPort::SetReadTimeout(int timeout) {
  readTimeout = timeout;
  return 0;
}

int SerialPort::SetPortEvent(shared_ptr<SerialPortEvent> event) {
  pEvent = event;

  return 0;
}
// int SerialPort::Read(char *buffer, int length) {
//   int ret = read(fdSp, buffer, length);
//   if (ret == 0) {
//     ret = access(portName.c_str(), F_OK);
//   } else {
//     auto evt = pEvent.lock();
//     if (evt != nullptr) {
//       evt->OnReceive(const_cast<char *>(buffer), ret);
//     }
//   }
//   return ret;
// }
int SerialPort::Read(char *buffer, int length) {
  if (fdSp < 0) {
    int ret = Open();
    if (ret < 0) return -1;
  }

  // ssize_t readN = read(fdSp, buffer, length);
  // if (readN > 0) {
  //   auto evt = pEvent.lock();
  //   if (evt != nullptr) {
  //     evt->OnReceive(const_cast<char *>(buffer), readN);
  //   }
  //   return readN;
  // }

  // int poll_ret = poll(1000, SerialPort::SELECT_READ);
  // //如果poll出错
  // if (-1 == poll_ret) {
  //   return -1;
  // }
  // //超时
  // if (0 == poll_ret) {
  //   return -2;
  // }
  // auto evt = pEvent.lock();
  // if (evt != nullptr) {
  //   evt->OnReceive(const_cast<char *>(buffer), readN);
  // }
  // return readN;
  ssize_t nRead;
  int len = length;
  nRead = poll(1000, SerialPort::SELECT_READ);

  if (-1 == nRead) {
    auto evt = pEvent.lock();
    if (evt != nullptr) {
      evt->OnReceive(const_cast<char *>(buffer), nRead);
    }
    return -1;
  }

  //超时
  if (0 == nRead) {
    auto evt = pEvent.lock();
    if (evt != nullptr) {
      evt->OnReceive(const_cast<char *>(buffer), nRead);
    }
    return -2;
  }
  nRead = read(fdSp, buffer, length);
  auto evt = pEvent.lock();
  if (evt != nullptr) {
    evt->OnReceive(const_cast<char *>(buffer), nRead);
  }
  return nRead;
}

int SerialPort::Write(const char *buffer, int length) {
  auto evt = pEvent.lock();
  struct timeval sTime;
  gettimeofday(&sTime, NULL);
  long tempL = sTime.tv_sec * 1000 + sTime.tv_usec / 1000;
  if (tempL - lastSendTime < 10) {
    std::this_thread::sleep_for(10ms);
    tempL += 10;
  }
  lastSendTime = tempL;
  auto rc = write(fdSp, buffer, length);

  if (evt != nullptr) {
    evt->OnSend(const_cast<char *>(buffer), length);
  }

  return rc;
}

bool SerialPort::poll(int timeout, int mode) {
  pollfd pollBuf;
  memset(&pollBuf, 0, sizeof(pollfd));
  pollBuf.fd = fdSp;
  if (mode & SerialPort::SELECT_READ) pollBuf.events |= POLLIN;
  if (mode & SerialPort::SELECT_WRITE) pollBuf.events |= POLLOUT;
  int rc;
  do {
    rc = ::poll(&pollBuf, 1, timeout);
  } while (rc < 0 && errno == EINTR);
  if (rc == 0) {
    if (mode & SerialPort::SELECT_READ) {
      // Debug("########## read poll time out :{}", timeout_);
    } else {
      // Debug("########## write poll time out :{}", timeout_);
    }
  }
  return rc > 0;
}
}  // namespace util
}  // namespace xassets