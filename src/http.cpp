#include "http.hpp"

simp::http::http () {

}
simp::http::~http() {

}
simp::http::http (const http& h) {
    this->buffer = h.buffer;
    this->header = h.header;
}
simp::http::http (http&& h) {
    this->buffer = std::move(h.buffer);
    this->header = std::move(h.header);
}
simp::http& simp::http::operator=(const http& h) {
    this->buffer = h.buffer;
    this->header = h.header;
    return *this;
}
simp::http& simp::http::operator=(http&& h) {
    this->buffer = std::move(h.buffer);
    this->header = std::move(h.header);
    return *this;
}
void simp::http::addheaderpart (std::string key, std::string value) {
    this->header.push_back({ key, value });
}
void simp::http::setbuffer (std::vector<uint8_t> b) {
    this->buffer = std::move(b);
}
std::vector<uint8_t>& simp::http::getbuffer () {
    return this->buffer;
}
simp::RESPONSE simp::http::send () {

    return RESPONSE::OK;
}
simp::RESPONSE simp::http::recv () {

    return RESPONSE::OK;
}