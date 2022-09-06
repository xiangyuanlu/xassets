/**
 * Created by zhangliang on 2016/5/25.
 */
requirejs([], (common) => {
  console.log('load main.js');
  requirejs(['/pages/test-a/index.js?ts=' + new Date().getMilliseconds()]);
});
