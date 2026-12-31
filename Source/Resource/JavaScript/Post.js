/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

helpers = function() {
  MediaInfoLib.MediaInfo.prototype.Open = function(file, callback) {
    var _this = this, offset = 0, CHUNK_SIZE = 1024 * 1024;

    if (file.constructor !== File)
      return; //wrong argument

    _this.Option('File_FileName', file.name);
    _this.Open_Buffer_Init(file.size, 0);

    // error is undefined if the file is correctly parsed
    var finish = function(error) {
      typeof callback==="function"&&callback(error);
    };

    var loop = function(length) {
      var r = new FileReader();
      var blob = file.slice(offset, offset + length);
      r.onload = r.onerror = processChunk;
      r.readAsArrayBuffer(blob);
    };

    var processChunk = function(e) {
      if (e.target.error !== null) {
        finish(e.target.error);
        return;
      }

      var finished;
      try {
        var state = _this.Open_Buffer_Continue(e.target.result);

        // Bit 3 set means finalized, a request to go elsewhere is not for this parsing
        finished = state&0x08 || e.target.result.byteLength < 1;
        if (finished) {
          _this.Open_Buffer_Finalize();
        } else {
          //Test if there is a MediaInfo request to go elsewhere
          var seekTo = _this.Open_Buffer_Continue_Goto_Get();
          if(seekTo === -1) {
            offset += e.target.result.byteLength;
          } else {
            offset = seekTo;
            _this.Open_Buffer_Init(file.size, seekTo); // Inform MediaInfo we have seek
          }
        }
      } catch (error) { // The caller of Open() can not catch it. The module may be aborted (e.g. not enough memory), so no more call to it
        finish(error);
        return;
      }

      if (finished)
        finish();
      else
        loop(CHUNK_SIZE);
    };

    // Start
    loop(CHUNK_SIZE);
  };
};

if (typeof MediaInfoLib.ready !== 'undefined') {
  MediaInfoLib.ready.then(helpers);
}
else {
  addOnPostRun(helpers);
}
