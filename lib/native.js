const os = require('os');

const nativePath = '../build/Release/node-mdbx-native';

const { CppMdbx } = require(nativePath);
exports.CppMdbx = CppMdbx;