# Maintainer: Paul Klein <paulddq@gmail.com>

pkgname=com.qq.weixin.work.deepin
pkgver=4.1.32.6005deepin11~spark1
pkgrel=1
pkgdesc="Deepin Wine 版企业微信 | Deepin-wine Wecom"
arch=('i686' 'x86_64')
url="https://dl.ekko.pp.ua/"
license=('custom')
depends=(
    'spark-dwine-helper'
    'deepin-wine8-stable'
)
source=(
    "${url}${pkgname}-${pkgver}_all.deb"
    "https://github.com/anthonyfok/fonts-wqy-microhei/raw/refs/heads/master/wqy-microhei.ttc"
)
sha256sums=('d9e4514320f5ca2afc36eb8b5018edff94d4517d14a3acf6a27ba5bd4bb52f57'
            'e4bca8df123ce01b104780f576ea1a58b9a5ff1662a91124b6d3180cb6c88212')

install="wecom.install"

package() {
    bsdtar -xf "${srcdir}/data.tar.xz" -C "${pkgdir}/"
    rm -f "${pkgdir}/..deb"
    rm -rf "${pkgdir}/.lock"

    install -Dm644 "wqy-microhei.ttc" "${pkgdir}/usr/share/fonts/truetype/wqy/wqy-microhei.ttc"
    cp -rf ${pkgdir}/opt/apps/${pkgname}/entries/* "${pkgdir}/usr/share/"
}
